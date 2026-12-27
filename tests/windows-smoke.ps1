# Run on the Windows CI host or an otherwise idle test account.
$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest
Add-Type -TypeDefinition @'
using System;
using System.Runtime.InteropServices;
public static class BaiSmoke {
  [DllImport("user32.dll", CharSet=CharSet.Unicode)]
  public static extern IntPtr FindWindowW(string cls, string name);
  // Keep native NULL inside C#: a PowerShell string conversion can produce "".
  public static IntPtr ByClass(string cls) { return FindWindowW(cls, null); }
  [StructLayout(LayoutKind.Sequential)]
  public struct Rect { public int left, top, right, bottom; }
  [DllImport("user32.dll")]
  static extern bool GetWindowRect(IntPtr h, out Rect r);
  [DllImport("user32.dll")] public static extern bool PrintWindow(IntPtr h,IntPtr dc,uint flags);
  [DllImport("user32.dll")] public static extern bool GetClientRect(IntPtr h,out Rect rect);
  [DllImport("user32.dll")]
  static extern IntPtr MonitorFromWindow(IntPtr h, uint flags);
  public static string Shape(IntPtr h) {
    Rect r;
    if (!IsWindowVisible(h) || !GetWindowRect(h, out r) ||
        MonitorFromWindow(h, 0) == IntPtr.Zero) return "hidden/offscreen";
    int w = r.right-r.left, ht = r.bottom-r.top;
    if (w < 96 || ht < 48) return "empty";
    return w == ht ? "square" : (w > ht ? "wide" : "portrait");
  }
  [DllImport("user32.dll")]
  public static extern UInt32 GetWindowThreadProcessId(IntPtr hwnd, out UInt32 pid);
  [DllImport("user32.dll")]
  public static extern IntPtr GetDlgItem(IntPtr h,int id);
  [DllImport("user32.dll", CharSet=CharSet.Unicode, ExactSpelling=true)]
  public static extern IntPtr SendMessageW(IntPtr hwnd, uint msg, IntPtr wp, string value);
  [DllImport("user32.dll")]
  public static extern bool IsWindowVisible(IntPtr h);
  [DllImport("user32.dll")]
  public static extern bool PostMessageW(IntPtr h,uint msg,IntPtr wp,IntPtr lp);
  [DllImport("user32.dll", EntryPoint="GetWindowLongPtrW")]
  public static extern IntPtr GetWindowLongPtrW(IntPtr h, int field);
}
'@
function Find-BaiWindow([string]$Class) {
    $handle = [BaiSmoke]::ByClass($Class)
    if ($handle -ne [IntPtr]::Zero) {
        [uint32]$ownerId = 0
        [void][BaiSmoke]::GetWindowThreadProcessId($handle, [ref]$ownerId)
        if ($ownerId -eq $proc.Id) { return $handle }
    }
    return [IntPtr]::Zero
}
function Save-BaiPanel([string]$Name) {
    # Capture only our new test profile's panel, never other windows or desktop pixels.
    if ($env:BAI_QA_PANELS -ne '1') { return }
    Add-Type -AssemblyName System.Drawing
    $r = New-Object BaiSmoke+Rect
    if (![BaiSmoke]::GetClientRect($panel,[ref]$r)) { throw "Panel bounds missing" }
    $bmp = [Drawing.Bitmap]::new($r.right,$r.bottom)
    try {
        $g = [Drawing.Graphics]::FromImage($bmp)
        $dc = $g.GetHdc()
        try {
            if (![BaiSmoke]::PrintWindow($panel,$dc,1)) { throw "Panel capture failed" }
        } finally { $g.ReleaseHdc($dc); $g.Dispose() }
        $bmp.Save((Join-Path $PSScriptRoot "../obj/$Name.png"),[Drawing.Imaging.ImageFormat]::Png)
    } finally { $bmp.Dispose() }
}
function Invoke-BaiCommand([int]$Control) {
    $ctrl = [BaiSmoke]::GetDlgItem($panel,$Control)
    if ($ctrl -eq [IntPtr]::Zero) { throw "Missing control $Control" }
    if (![BaiSmoke]::PostMessageW($panel,0x111,[IntPtr]$Control,$ctrl)) {throw "Command failed"}
    $expected = switch ($Control) {
        212 { 'square' }
        214 { 'wide' }
        215 { 'wide' }
    }
    Start-Sleep -Milliseconds 620
    if ($expected) {
        for ($i=0; $i -lt 30 -and [BaiSmoke]::Shape($pet) -ne $expected; $i++) {
            Start-Sleep -Milliseconds 100
        }
        if ([BaiSmoke]::Shape($pet) -ne $expected) {throw "Unexpected posture after $Control, actual=$([BaiSmoke]::Shape($pet)), exited=$($proc.HasExited), responding=$($proc.Responding)"}
    }
    if ($Control -in 212,210) {
        $data = [IO.File]::ReadAllBytes((Join-Path $privateRoot 'BaiDesktopPreview\appearance.dat'))
        if ($data.Length -ne 16 -or [BitConverter]::ToUInt32($data,0) -ne 0x33494142 -or
            [BitConverter]::ToInt32($data,4) -ne ($Control-210)) {throw "View not saved after $Control"}
    }
    if ($proc.HasExited) {throw "Bai quit on control $Control"}
}
if ([BaiSmoke]::ByClass("Bai.Pet.1") -ne [IntPtr]::Zero) {
    throw "Close the existing instance before running the smoke test."
}
$previous = $env:LOCALAPPDATA
$privateRoot = Join-Path ([IO.Path]::GetTempPath()) ('bai-check-' + [Guid]::NewGuid().ToString('N'))
New-Item -Path $privateRoot -ItemType Directory | Out-Null
$env:LOCALAPPDATA = $privateRoot
$proc = $null
try {
    $withDemo = $env:BAI_QA_REEL -eq '1'
    $program = if ($withDemo) { '../obj/ReelTest.exe' } else { '../Bai.exe' }
    $proc = Start-Process -FilePath (Join-Path $PSScriptRoot $program) -WorkingDirectory $privateRoot -PassThru
    $pet = [IntPtr]::Zero
    for ($i=0; $i -lt 100; $i++){
        if ($proc.HasExited) { throw "Exit during startup" }
        $pet = Find-BaiWindow 'Bai.Pet.1'
        if ([BaiSmoke]::IsWindowVisible($pet)) {break}
        Start-Sleep -Milliseconds 150
    }
    if (![BaiSmoke]::IsWindowVisible($pet)) {throw "No visible pet window (handle=$pet, responding=$($proc.Responding))"}
    $oldLookup = [BaiSmoke]::FindWindowW('Bai.Pet.1',$null)
    Write-Host "Legacy title lookup matched: $($oldLookup -eq $pet). Class and PID verified. Shape: $([BaiSmoke]::Shape($pet))"
    if ([BaiSmoke]::Shape($pet) -notin 'portrait','square') {throw 'Invalid initial pet geometry'}
    $exStyle = [BaiSmoke]::GetWindowLongPtrW($pet, -20).ToInt64()
    if (($exStyle -band 0x80000) -eq 0) {throw "Layered window unavailable"}
    $panel = Find-BaiWindow 'Bai.Room.1'
    if ($panel -eq [IntPtr]::Zero) {throw 'Missing control panel'}
    if ($withDemo) {
        # Send input only to this isolated test instance. No system mouse events.
        Invoke-BaiCommand 211
        Invoke-BaiCommand 110
        # Exercise both directions while still in the seated viewport.
        Invoke-BaiCommand 115
        Start-Sleep -Milliseconds 1550
        Invoke-BaiCommand 211
        Start-Sleep -Milliseconds 1550
        $book = [IO.File]::ReadAllBytes((Join-Path $privateRoot 'windows-book.bin'))
        if ($book.Length -ne 4 -or [BitConverter]::ToUInt32($book,0) -ne 255) {
            throw 'Incomplete seated reading transition'
        }
        Write-Host 'PASS - 4 opening and 4 closing phases presented'
        # Use the actual wing input, not a test-only command. Recording
        # has already begun with seated reading, so this gesture appears
        # before the original hand-offering reel cues.
        $rect = New-Object BaiSmoke+Rect
        if (![BaiSmoke]::GetClientRect($pet,[ref]$rect)) {throw 'No pet geometry'}
        $x = [int]($rect.right * .18)
        $y = [int]($rect.bottom * .34)
        $pt = [IntPtr](($y -shl 16) -bor $x)
        if (![BaiSmoke]::PostMessageW($pet,0x201,[IntPtr]1,$pt)) {throw 'Wing down failed'}
        Start-Sleep -Milliseconds 180
        if (![BaiSmoke]::PostMessageW($pet,0x202,[IntPtr]::Zero,$pt)) {throw 'Wing up failed'}
        Start-Sleep -Milliseconds 3550
        $stretchPath = Join-Path $privateRoot 'windows-stretch.bin'
        $stretch = [IO.File]::ReadAllBytes($stretchPath)
        if ($stretch.Length -ne 8 -or [BitConverter]::ToUInt32($stretch,0) -ne 15 -or
            [BitConverter]::ToUInt32($stretch,4) -eq 0) {throw 'Incomplete seated wing stretch'}
        Copy-Item -LiteralPath $stretchPath -Destination (Join-Path $PSScriptRoot '../obj/windows-stretch.bin')
        Write-Host 'PASS - all four wing stretch phases presented'
        # Experimental life gesture: actual forehead hold/release, no test-only command.
        $rect = New-Object BaiSmoke+Rect
        if (![BaiSmoke]::GetClientRect($pet,[ref]$rect)) {throw 'No pet geometry'}
        $x = [int]($rect.right * .46)
        $y = [int]($rect.bottom * .21)
        $pt = [IntPtr](($y -shl 16) -bor $x)
        if (![BaiSmoke]::PostMessageW($pet,0x201,[IntPtr]1,$pt)) {throw 'Forehead down failed'}
        Start-Sleep -Milliseconds 770
        if (![BaiSmoke]::PostMessageW($pet,0x202,[IntPtr]::Zero,$pt)) {throw 'Forehead up failed'}
        Start-Sleep -Milliseconds 5300
        $lifePath = Join-Path $privateRoot 'windows-life.bin'
        $life = [IO.File]::ReadAllBytes($lifePath)
        if ($life.Length -ne 8 -or [BitConverter]::ToUInt32($life,0) -ne 15 -or
            [BitConverter]::ToUInt32($life,4) -eq 0) {throw 'Incomplete experimental life gesture'}
        Copy-Item -LiteralPath $lifePath -Destination (Join-Path $PSScriptRoot '../obj/windows-life.bin')
        Write-Host 'PASS - all four experimental life phases presented'
        foreach ($suit in @(190,111)) {
            Invoke-BaiCommand $suit
            $rect = New-Object BaiSmoke+Rect
            if (![BaiSmoke]::GetClientRect($pet,[ref]$rect)) {throw 'No pet geometry'}
            $x = [int]($rect.right * .28)
            $y = [int]($rect.bottom * .46)
            $pt = [IntPtr](($y -shl 16) -bor $x)
            if (![BaiSmoke]::PostMessageW($pet,0x201,[IntPtr]1,$pt)) {throw 'Hand down failed'}
            if ($suit -eq 190) {Start-Sleep -Milliseconds 2140}
            else {Start-Sleep -Milliseconds 70}
            if (![BaiSmoke]::PostMessageW($pet,0x202,[IntPtr]::Zero,$pt)) {throw 'Hand up failed'}
            if ($suit -eq 190) {Start-Sleep -Milliseconds 1380}
            else {Start-Sleep -Milliseconds 2380}
        }
        Invoke-BaiCommand 110
        Invoke-BaiCommand 220
        Start-Sleep -Milliseconds 2640
        $play = [BaiSmoke]::GetDlgItem($panel,218)
        if ($play -eq [IntPtr]::Zero -or ![BaiSmoke]::PostMessageW($panel,0x111,[IntPtr]218,$play)) {throw 'No demo control'}
        Start-Sleep -Seconds 26
        if ($proc.HasExited) {throw 'Exit during native demo'}
        if (![BaiSmoke]::PostMessageW($pet,0x10,[IntPtr]::Zero,[IntPtr]::Zero)) {throw 'Close failed'}
        if (!$proc.WaitForExit(8000) -or $proc.ExitCode -ne 0) {throw 'Unclean demo exit'}
        $events = Join-Path $privateRoot 'windows-cues.bin'
        $markers = [IO.File]::ReadAllBytes($events)
        if ($markers.Length -ne 28) {throw 'Missing reading or hand events'}
        $priorCue = 0
        for ($i=0; $i -lt 28; $i+=4) {
            $t = [BitConverter]::ToUInt32($markers,$i)
            if ($t -le $priorCue) {throw 'Invalid hand event order'}
            Write-Host "Native cue $i at $t ms"
            $priorCue=$t
        }
        Copy-Item -LiteralPath $events -Destination (Join-Path $PSScriptRoot '../obj/windows-cues.bin')
        $timeline = Join-Path $privateRoot 'windows-present.bin'
        $stamps = [IO.File]::ReadAllBytes($timeline)
        if ($stamps.Length -lt 400 -or ($stamps.Length % 4) -ne 0) {throw 'Invalid presentation timeline'}
        for ($i=4; $i -lt $stamps.Length; $i+=4) {
            if ([BitConverter]::ToUInt32($stamps,$i) -lt [BitConverter]::ToUInt32($stamps,$i-4)) {throw 'Clock moved backwards'}
        }
        Copy-Item -LiteralPath $timeline -Destination (Join-Path $PSScriptRoot '../obj/windows-present.bin')
        Write-Host "PASS - $($stamps.Length/4) successful presentations, including unsampled frames"
        Add-Type -Path (Join-Path $PSScriptRoot 'NativeReel.cs')
        $frames = [NativeReel]::Pack((Join-Path $privateRoot 'windows-reel.raw'), (Join-Path $PSScriptRoot '../obj/windows-reel.gz'))
        if ($frames -lt 100) {throw "Incomplete native clip ($frames valid frames)"}
        Write-Host "PASS - Windows presented $frames frames of the native test build"
        return
    }
    foreach ($cmd in @(106,212,214,215,213,213,210)) {Invoke-BaiCommand $cmd}
    Invoke-BaiCommand 108
    if (![BaiSmoke]::IsWindowVisible([BaiSmoke]::GetDlgItem($panel,238))) {throw 'Missing wardrobe'}
    Invoke-BaiCommand 240
    Save-BaiPanel 'wardrobe'
    Invoke-BaiCommand 244
    Save-BaiPanel 'closeup'
    Invoke-BaiCommand 245
    Invoke-BaiCommand 100
    Save-BaiPanel 'home'
    Invoke-BaiCommand 109
    Invoke-BaiCommand 246
    $memo = [BaiSmoke]::GetDlgItem($panel,249)
    if (![BaiSmoke]::IsWindowVisible($memo)) {throw "Missing memory editor"}
    [void][BaiSmoke]::SendMessageW($memo,12,[IntPtr]::Zero,'星光要多久抵达地球 | 要看恒星离我们多远')
    Invoke-BaiCommand 250
    $memory = [IO.File]::ReadAllBytes((Join-Path $privateRoot 'BaiDesktopPreview\keepsakes.dat'))
    if ($memory.Length -ne 704 -or [BitConverter]::ToInt32($memory,8) -le 0) { throw 'Missing memory' }
    Save-BaiPanel 'memories'
    Invoke-BaiCommand 254
    Save-BaiPanel 'reveal'
    Write-Host 'PASS - outfit preview, apply and locally saved memory'
    Invoke-BaiCommand 107
    Invoke-BaiCommand 231
    foreach ($id in 233,234) {
        $edit = [BaiSmoke]::GetDlgItem($panel,$id)
        if (![BaiSmoke]::IsWindowVisible($edit)) { throw "Missing star editor $id" }
        $value = if ($id -eq 233) { 'Physics' } else { '35' }
        if ([BaiSmoke]::SendMessageW($edit,12,[IntPtr]::Zero,$value) -eq [IntPtr]::Zero) { throw "Cannot edit $id" }
    }
    Invoke-BaiCommand 235
    $cards = [IO.File]::ReadAllBytes((Join-Path $privateRoot 'BaiDesktopPreview\stars.dat'))
    if ($cards.Length -ne 220 -or [BitConverter]::ToInt32($cards,76) -ne 35 -or
        [Text.Encoding]::Unicode.GetString($cards,80,14) -ne 'Physics') {throw 'Second star not saved'}
    Invoke-BaiCommand 237
    if (![BaiSmoke]::IsWindowVisible([BaiSmoke]::GetDlgItem($panel,150))) {throw 'Focus page missing'}
    Invoke-BaiCommand 117
    Write-Host 'PASS - star card saved in slot 2, focus controls opened'
    if (![BaiSmoke]::PostMessageW($pet,0x10,[IntPtr]::Zero,[IntPtr]::Zero)) {throw "Close failed"}
    if (!$proc.WaitForExit(8000)) { throw "Timed out on clean exit" }
    if ($proc.ExitCode -ne 0) {throw "Exit code $($proc.ExitCode)"}
    foreach ($file in @("profile.dat","appearance.dat")){
        if (!(Test-Path -LiteralPath (Join-Path $privateRoot "BaiDesktopPreview\$file"))) {throw "Failed to save $file"}
    }
    Write-Host 'PASS - startup, controls, layered window, postures and clean shutdown'
} finally {
    $env:LOCALAPPDATA = $previous
    if ($null -ne $proc -and !$proc.HasExited) { $proc.Kill(); [void]$proc.WaitForExit(3000) }
    if (Test-Path -LiteralPath $privateRoot) { Remove-Item -LiteralPath $privateRoot -Recurse -Force }
}
