# Build the actual Windows identity from src/version.h, then verify the
# compiled PE and embedded manifest. Works with Windows PowerShell 5.1.
param(
    [Parameter(Mandatory=$true)][ValidateSet('Generate','Verify')][string]$Mode,
    [string]$Root = ''
)
$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest
if ([string]::IsNullOrEmpty($Root)) { $Root = Split-Path -Parent (Split-Path -Parent $MyInvocation.MyCommand.Path) }
$rootPath = (Resolve-Path -LiteralPath $Root).Path
$header = Get-Content -LiteralPath (Join-Path $rootPath 'src/version.h') -Raw -Encoding UTF8
function Read-Integer([string]$Name) {
    $pattern = '(?m)^#define\s+' + [regex]::Escape($Name) + '\s+([0-9]+)\s*$'
    $match = [regex]::Matches($header,$pattern)
    if ($match.Count -ne 1) {throw "Missing or duplicate $Name in src/version.h"}
    $value = [int]$match[0].Groups[1].Value
    if ($value -lt 0 -or $value -gt 65535) {throw "Invalid VERSIONINFO component $Name"}
    return $value
}
function Read-Text([string]$Name,[bool]$Wide) {
    $prefix = if ($Wide) { 'L' } else { '' }
    $pattern = '(?m)^#define\s+' + [regex]::Escape($Name) + '\s+' + $prefix + '"([^"\r\n]+)"\s*$'
    $match = [regex]::Matches($header,$pattern)
    if ($match.Count -ne 1) {throw "Missing or duplicate $Name in src/version.h"}
    return $match[0].Groups[1].Value
}
$major = Read-Integer 'BAI_VERSION_MAJOR'
$minor = Read-Integer 'BAI_VERSION_MINOR'
$patch = Read-Integer 'BAI_VERSION_PATCH'
$preview = Read-Integer 'BAI_VERSION_PREVIEW'
$parts = @($major,$minor,$patch,$preview)
$version = $parts -join '.'
$tuple = $parts -join ','
$product = Read-Text 'BAI_PRODUCT_NAME' $true
$label = Read-Text 'BAI_RELEASE_LABEL' $true
$channel = Read-Text 'BAI_ARTIFACT_CHANNEL' $false
if ($product.Contains('\') -or $label.Contains('\') -or $channel -notmatch '^[A-Za-z0-9]+$') {throw 'Invalid identity field encoding'}
$display = "$major.$minor.$patch $label"
$semver = "$major.$minor.$patch"
if ($preview -ne 0) { throw "Stable build requires revision zero" }
$description = "$product $display"
$package = "Bai-$semver-Windows-x64"
$obj = Join-Path $rootPath 'obj'
$utf8 = New-Object System.Text.UTF8Encoding($false)
if ($Mode -eq 'Generate') {
    if (!(Test-Path -LiteralPath $obj)) { [void](New-Item -ItemType Directory -Path $obj) }
    # All original art and resource IDs live in app.rc, unchanged. Only
    # these two objects are generated at build time from the shared identity.
    $rc = @"
LANGUAGE 0x04, 0x02
1 VERSIONINFO
FILEVERSION $tuple
PRODUCTVERSION $tuple
FILEFLAGSMASK 0x3fL
FILEFLAGS 0x0L
FILEOS 0x40004L
FILETYPE 0x1L
FILESUBTYPE 0
BEGIN
 BLOCK "StringFileInfo"
 BEGIN
  BLOCK "080404B0"
  BEGIN
   VALUE "FileDescription", "$description\0"
   VALUE "FileVersion", "$semver\0"
   VALUE "InternalName", "Bai\0"
   VALUE "OriginalFilename", "Bai.exe\0"
   VALUE "ProductName", "$product\0"
   VALUE "ProductVersion", "$semver\0"
  END
 END
 BLOCK "VarFileInfo"
 BEGIN
  VALUE "Translation", 0x0804, 1200
 END
END
"@
    # Parent app.rc declares code_page(65001); Microsoft RC does not
    # support a code_page pragma in an included resource file.
    [IO.File]::WriteAllText((Join-Path $obj 'version.rcinc'),($rc + "`r`n"),$utf8)
    $manifest = Get-Content -LiteralPath (Join-Path $rootPath 'app.manifest') -Raw -Encoding UTF8
    if ([regex]::Matches($manifest,'@BAI_FILE_VERSION@').Count -ne 1 -or [regex]::Matches($manifest,'@BAI_FILE_DESCRIPTION@').Count -ne 1) {throw 'Manifest identity placeholders invalid'}
    $manifest = $manifest.Replace('@BAI_FILE_VERSION@',$version).Replace('@BAI_FILE_DESCRIPTION@',[System.Security.SecurityElement]::Escape($description))
    [IO.File]::WriteAllText((Join-Path $obj 'app.manifest'),$manifest,$utf8)
    Write-Host "Generated $version identity: $description"
    exit 0
}
$exe = Join-Path $rootPath 'Bai.exe'
if (!(Test-Path -LiteralPath $exe)) {throw 'Bai.exe missing after link'}
$info = [Diagnostics.FileVersionInfo]::GetVersionInfo($exe)
$fileFixed = @($info.FileMajorPart,$info.FileMinorPart,$info.FileBuildPart,$info.FilePrivatePart) -join '.'
$productFixed = @($info.ProductMajorPart,$info.ProductMinorPart,$info.ProductBuildPart,$info.ProductPrivatePart) -join '.'
if ($fileFixed -cne $version -or $productFixed -cne $version -or $info.FileVersion -cne $semver -or $info.ProductVersion -cne $semver -or
    $info.ProductName -cne $product -or $info.FileDescription -cne $description -or $info.InternalName -cne 'Bai' -or $info.OriginalFilename -cne 'Bai.exe' -or $info.IsPreRelease) {
    throw "Linked PE identity mismatch: fixed=$fileFixed / $productFixed, strings=$($info.FileVersion) / $($info.ProductVersion), product=$($info.ProductName), description=$($info.FileDescription)"
}
# Extract the actual embedded RT_MANIFEST #1; checking only source XML
# cannot prove the linker embedded the same identity as VERSIONINFO.
$embedded = Join-Path $obj 'linked-app.manifest'
if (Get-Command mt.exe -ErrorAction SilentlyContinue) {
    & mt.exe -nologo ("-inputresource:{0};#1" -f $exe) ("-out:{0}" -f $embedded)
    if ($LASTEXITCODE -ne 0 -or !(Test-Path -LiteralPath $embedded)) {throw 'Could not extract embedded PE manifest'}
} else {
    # Zig-only builds use the Win32 resource loader. The data file flag
    # ensures none of the executable's code runs during verification.
    if (-not ('BaiResources' -as [type])) {
        Add-Type -TypeDefinition @'
using System;
using System.Runtime.InteropServices;
public static class BaiResources {
    [DllImport("kernel32", CharSet=CharSet.Unicode)]
    public static extern IntPtr LoadLibraryEx(string file, IntPtr reserved, uint flags);
    [DllImport("kernel32", CharSet=CharSet.Unicode)]
    public static extern IntPtr FindResource(IntPtr module, IntPtr name, IntPtr type);
    [DllImport("kernel32")] public static extern IntPtr LoadResource(IntPtr module, IntPtr resource);
    [DllImport("kernel32")] public static extern IntPtr LockResource(IntPtr resource);
    [DllImport("kernel32")] public static extern int SizeofResource(IntPtr module, IntPtr resource);
    [DllImport("kernel32")] public static extern bool FreeLibrary(IntPtr module);
}
'@
    }
    $module = [BaiResources]::LoadLibraryEx($exe,[IntPtr]::Zero,2)
    if ($module -eq [IntPtr]::Zero) {throw 'Cannot open linked executable'}
    try {
        $resource = [BaiResources]::FindResource($module,[IntPtr]1,[IntPtr]24)
        $size = [BaiResources]::SizeofResource($module,$resource)
        if ($size -le 0) {throw 'Manifest resource missing'}
        $data = [BaiResources]::LockResource([BaiResources]::LoadResource($module,$resource))
        $bytes = New-Object byte[] $size
        [Runtime.InteropServices.Marshal]::Copy($data,$bytes,0,$size)
        [IO.File]::WriteAllBytes($embedded,$bytes)
    } finally { [void][BaiResources]::FreeLibrary($module) }
}
$xml = New-Object System.Xml.XmlDocument
$xml.Load($embedded)
$identity = $xml.SelectSingleNode("/*[local-name()='assembly']/*[local-name()='assemblyIdentity']")
$descr = $xml.SelectSingleNode("/*[local-name()='assembly']/*[local-name()='description']")
if ($null -eq $identity -or $null -eq $descr -or $identity.GetAttribute('name') -cne 'Bai.Desktop' -or $identity.GetAttribute('version') -cne $version -or
    $identity.GetAttribute('processorArchitecture') -cne 'amd64' -or $descr.InnerText -cne $description) {throw 'Embedded manifest identity mismatch'}
Write-Host "PASS linked PE fixed/string version $version, Chinese ProductName/FileDescription, stable flag and embedded amd64 manifest"
if ($env:GITHUB_OUTPUT) {
    [IO.File]::AppendAllText($env:GITHUB_OUTPUT,"package_name=$package`nfile_version=$version`n",$utf8)
}
