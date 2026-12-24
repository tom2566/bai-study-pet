# Run on the Windows CI host or an otherwise idle test account.
$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest
Add-Type -TypeDefinition @'
using System;
using System.Runtime.InteropServices;
public static class BaiSmoke {
  [DllImport("user32.dll", CharSet=CharSet.Unicode)]
  public static extern IntPtr FindWindowW(string cls, string name);
  [DllImport("user32.dll")]
  public static extern UInt32 GetWindowThreadProcessId(IntPtr hwnd, out UInt32 pid);
  [DllImport("user32.dll")]
  public static extern IntPtr GetDlgItem(IntPtr h,int id);
  [DllImport("user32.dll")]
  public static extern bool IsWindowVisible(IntPtr h);
  [DllImport("user32.dll")]
  public static extern bool PostMessageW(IntPtr h,uint msg,IntPtr wp,IntPtr lp);
  [DllImport("user32.dll", EntryPoint="GetWindowLongPtrW")]
  public static extern IntPtr GetWindowLongPtrW(IntPtr h, int field);
}
'@
function Find-BaiWindow([string]$Class) {
    $handle = [BaiSmoke]::FindWindowW($Class,$null)
    if ($handle -ne [IntPtr]::Zero) {
        [uint32]$ownerId = 0
        [void][BaiSmoke]::GetWindowThreadProcessId($handle, [ref]$ownerId)
        if ($ownerId -eq $proc.Id) { return $handle }
    }
    return [IntPtr]::Zero
}
function Invoke-BaiCommand([int]$Control) {
    $ctrl = [BaiSmoke]::GetDlgItem($panel,$Control)
    if ($ctrl -eq [IntPtr]::Zero) { throw "Missing control $Control" }
    if (![BaiSmoke]::PostMessageW($panel,0x111,[IntPtr]$Control,$ctrl)) {throw "Command failed"}
    Start-Sleep -Milliseconds 620
    if ($proc.HasExited) {throw "Bai quit on control $Control"}
}
if ([BaiSmoke]::FindWindowW("Bai.Pet.1",$null) -ne [IntPtr]::Zero) {
    throw "Close the existing instance before running the smoke test."
}
$previous = $env:LOCALAPPDATA
$privateRoot = Join-Path ([IO.Path]::GetTempPath()) ('bai-check-' + [Guid]::NewGuid().ToString('N'))
New-Item -Path $privateRoot -ItemType Directory | Out-Null
$env:LOCALAPPDATA = $privateRoot
$proc = $null
try {
    $proc = Start-Process -FilePath (Join-Path $PSScriptRoot '..\Bai.exe') -PassThru
    $pet = [IntPtr]::Zero
    for ($i=0; $i -lt 100; $i++){
        if ($proc.HasExited) { throw "Exit during startup" }
        $pet = Find-BaiWindow 'Bai.Pet.1'
        if ([BaiSmoke]::IsWindowVisible($pet)) {break}
        Start-Sleep -Milliseconds 150
    }
    if (![BaiSmoke]::IsWindowVisible($pet)) {throw "No visible pet window"}
    $exStyle = [BaiSmoke]::GetWindowLongPtrW($pet, -20).ToInt64()
    if (($exStyle -band 0x80000) -eq 0) {throw "Layered window unavailable"}
    $panel = Find-BaiWindow 'Bai.Room.1'
    if ($panel -eq [IntPtr]::Zero) {throw 'Missing control panel'}
    foreach ($cmd in @(106,212,214,215,213,213,210)) {Invoke-BaiCommand $cmd}
    if (![BaiSmoke]::PostMessageW($pet,0x10,[IntPtr]::Zero,[IntPtr]::Zero)) {throw "Close failed"}
    if (!$proc.WaitForExit(8000)) { throw "Timed out on clean exit" }
    if ($proc.ExitCode -ne 0) {throw "Exit code $($proc.ExitCode)"}
    foreach ($file in @("profile.dat","appearance.dat")){
        if (!(Test-Path -LiteralPath (Join-Path $privateRoot "BaiDesktop\$file"))) {throw "Failed to save $file"}
    }
    Write-Host 'PASS - startup, controls, layered window, postures and clean shutdown'
} finally {
    $env:LOCALAPPDATA = $previous
    if ($null -ne $proc -and !$proc.HasExited) { $proc.Kill(); [void]$proc.WaitForExit(3000) }
    if (Test-Path -LiteralPath $privateRoot) { Remove-Item -LiteralPath $privateRoot -Recurse -Force }
}
