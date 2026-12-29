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
  [DllImport("user32.dll", CharSet=CharSet.Unicode, ExactSpelling=true)]
  static extern int GetWindowTextW(IntPtr h, System.Text.StringBuilder text, int capacity);
  public static string Title(IntPtr h) {
    var text = new System.Text.StringBuilder(256);
    GetWindowTextW(h, text, text.Capacity);
    return text.ToString();
  }
  [StructLayout(LayoutKind.Sequential)]
  public struct Rect { public int left, top, right, bottom; }
  [StructLayout(LayoutKind.Sequential)]
  public struct Point { public int x, y; }
  [DllImport("user32.dll")] public static extern bool GetCursorPos(out Point p);
  [DllImport("user32.dll")] public static extern bool SetCursorPos(int x,int y);
  [DllImport("user32.dll")]
  public static extern bool GetWindowRect(IntPtr h, out Rect r);
  [DllImport("user32.dll")] public static extern IntPtr GetForegroundWindow();
  [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr h);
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
  [DllImport("user32.dll", EntryPoint="SendMessageW", ExactSpelling=true)]
  private static extern IntPtr SendPoint(IntPtr h, uint msg, IntPtr wp, IntPtr point);
  public static bool Hits(IntPtr h,int x,int y) {
    return SendPoint(h,0x84,IntPtr.Zero,(IntPtr)((y<<16)|(x&65535))).ToInt64()==1;
  }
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
function Read-BaiMarker([string]$Path,[int]$Size,[int]$Attempts=80) {
    for ($i=0; $i -lt $Attempts; $i++) {
        if (Test-Path -LiteralPath $Path) {
            try {
                $bytes = [IO.File]::ReadAllBytes($Path)
                if ($bytes.Length -eq $Size) {return ,$bytes}
            } catch [IO.IOException] {
                # The native recorder may be closing the tiny marker now.
            }
        }
        Start-Sleep -Milliseconds 40
    }
    throw "Missing native recorder marker $Path"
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
    $description = [Diagnostics.FileVersionInfo]::GetVersionInfo((Resolve-Path -LiteralPath (Join-Path $PSScriptRoot $program)).Path).FileDescription
    if ([BaiSmoke]::Title($pet) -cne $description -or [BaiSmoke]::Title($panel) -cne $description) {throw "Runtime window title differs from linked PE description: pet=$([BaiSmoke]::Title($pet)), panel=$([BaiSmoke]::Title($panel)), expected=$description"}
    Write-Host "PASS - runtime title matches linked version metadata: $description"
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
        # True boot input at the registered opaque interior of the Moon boot.
        # This is the actual user's down/up path, not a hidden action command.
        $rect = New-Object BaiSmoke+Rect
        if (![BaiSmoke]::GetClientRect($pet,[ref]$rect)) {throw 'No boot geometry'}
        $x = [int]($rect.right * .387)
        $y = [int]($rect.bottom * .873)
        $pt = [IntPtr](($y -shl 16) -bor $x)
        if (![BaiSmoke]::PostMessageW($pet,0x201,[IntPtr]1,$pt)) {throw 'Boot down failed'}
        Start-Sleep -Milliseconds 100
        if (![BaiSmoke]::PostMessageW($pet,0x202,[IntPtr]::Zero,$pt)) {throw 'Boot up failed'}
        Start-Sleep -Milliseconds 4850
        $stepPath = Join-Path $privateRoot 'windows-step.bin'
        $step = Read-BaiMarker $stepPath 12 40
        $stepStart = [BitConverter]::ToUInt32($step,4)
        $stepEnd = [BitConverter]::ToUInt32($step,8)
        $stepElapsed = [long]$stepEnd - [long]$stepStart
        if ([BitConverter]::ToUInt32($step,0) -ne 15 -or $stepStart -le [BitConverter]::ToUInt32($life,4) -or $stepElapsed -lt 4050 -or $stepElapsed -gt 4900) {throw "Incomplete boot action, duration $stepElapsed ms"}
        Copy-Item -LiteralPath $stepPath -Destination (Join-Path $PSScriptRoot '../obj/windows-step.bin')
        Write-Host "PASS - four native boot response phases, $stepElapsed ms"
        # Explicit existing FLY button, separate from the built-in tour.
        Invoke-BaiCommand 213
        for ($i=0; $i -lt 20 -and [BaiSmoke]::Shape($pet) -ne 'square'; $i++) { Start-Sleep -Milliseconds 100 }
        if ([BaiSmoke]::Shape($pet) -ne 'square') {throw 'Flight did not enter airborne viewport'}
        Start-Sleep -Milliseconds 5400
        $flightPath = Join-Path $privateRoot 'windows-flight.bin'
        $flight = Read-BaiMarker $flightPath 12 40
        $flightStart = [BitConverter]::ToUInt32($flight,4)
        $flightEnd = [BitConverter]::ToUInt32($flight,8)
        $flightElapsed = [long]$flightEnd - [long]$flightStart
        if ([BitConverter]::ToUInt32($flight,0) -ne 15 -or $flightStart -le $stepEnd -or $flightElapsed -lt 5050 -or $flightElapsed -gt 6000 -or [BaiSmoke]::Shape($pet) -ne 'portrait') {throw "Incomplete manual flight or return, duration $flightElapsed ms"}
        Copy-Item -LiteralPath $flightPath -Destination (Join-Path $PSScriptRoot '../obj/windows-flight.bin')
        Write-Host "PASS - four native manual flight phases and return, $flightElapsed ms"
        # New authored mode uses an isolated real window geometry and actual
        # renderer markers rather than only checking that a command returned.
        Add-Type -AssemblyName System.Windows.Forms
        $authoredFixture = New-Object Windows.Forms.Form
        try {
            $authoredFixture.Text = 'Bai Authored Action Test Window'
            $authoredFixture.StartPosition = [Windows.Forms.FormStartPosition]::Manual
            $wa = [Windows.Forms.Screen]::PrimaryScreen.WorkingArea
            $pr=New-Object BaiSmoke+Rect
            if (![BaiSmoke]::GetClientRect($pet,[ref]$pr)) {throw 'Missing native authored viewport'}
            $ph=$pr.bottom;$artH=0;$pad=0
            for ($hh=130;$hh -le 960;$hh++) {
                $pp=[Math]::Max(8,[Math]::Floor($hh/30))
                if ($hh+2*$pp -eq $ph) {$artH=$hh;$pad=$pp;break}
            }
            if ($artH -eq 0) {throw 'Cannot derive authored viewport size'}
            $hip=[int]($pad+[Math]::Floor($artH*714/1000))
            $yt=[int]($wa.Top+$hip+105)
            if ($yt+120 -gt $wa.Bottom -or $wa.Width -lt 620) {throw 'Native authored test needs safe display geometry'}
            $authoredFixture.Bounds=[Drawing.Rectangle]::new($wa.Left+[int]($wa.Width*.23),$yt,[Math]::Min(400,[int]($wa.Width*.36)),[Math]::Min(200,$wa.Bottom-$yt-10))
            $authoredFixture.Show();$authoredFixture.Activate()
            for ($i=0;$i -lt 25 -and [BaiSmoke]::GetForegroundWindow() -ne $authoredFixture.Handle;$i++){
                [void][BaiSmoke]::SetForegroundWindow($authoredFixture.Handle)
                [Windows.Forms.Application]::DoEvents();Start-Sleep -Milliseconds 50
            }
            if ([BaiSmoke]::GetForegroundWindow() -ne $authoredFixture.Handle) {throw 'Authored test window did not gain foreground'}
            if (![BaiSmoke]::PostMessageW($panel,0x111,[IntPtr]260,[IntPtr]1)) {throw 'Authored perch command failed'}
            Start-Sleep -Milliseconds 600
            $authoredRect = New-Object BaiSmoke+Rect
            [void][BaiSmoke]::GetWindowRect($pet,[ref]$authoredRect)
            Write-Host "Authored test area=$($wa.Width)x$($wa.Height), pet=($($authoredRect.left),$($authoredRect.top)) artH=$artH"
            if (![BaiSmoke]::PostMessageW($panel,0x111,[IntPtr]261,[IntPtr]1)) {throw 'Authored reach command failed'}
            Start-Sleep -Milliseconds 4150
            $reachPath=Join-Path $privateRoot 'windows-authored-reach.bin'
            $reach=Read-BaiMarker $reachPath 12 40
            if ([BitConverter]::ToUInt32($reach,0) -ne 15) {throw 'Incomplete real authored arm quarters'}
            Copy-Item -LiteralPath $reachPath -Destination (Join-Path $PSScriptRoot '../obj/windows-authored-reach.bin')
            if (![BaiSmoke]::PostMessageW($panel,0x111,[IntPtr]262,[IntPtr]1)) {throw 'Authored flight command failed'}
            Start-Sleep -Milliseconds 5950
            $planPath=Join-Path $privateRoot 'windows-authored-plan.bin'
            if (Test-Path -LiteralPath $planPath) { $plan=[IO.File]::ReadAllBytes($planPath);$values=0..10 | ForEach-Object {[BitConverter]::ToInt32($plan,4*$_)};Write-Host ("Authored mode plan: " + ($values -join ",")) }
            $bodyPath=Join-Path $privateRoot 'windows-authored-flight.bin'
            $body=Read-BaiMarker $bodyPath 12 40
            if ([BitConverter]::ToUInt32($body,0) -ne 15 -or [BaiSmoke]::Shape($pet) -ne 'portrait') {throw 'Incomplete real authored flight quarters or return'}
            Copy-Item -LiteralPath $bodyPath -Destination (Join-Path $PSScriptRoot '../obj/windows-authored-flight.bin')
            Write-Host 'PASS - four authored arm quarters and four authored full-body rig quarters, actual seated return'
            if (![BaiSmoke]::PostMessageW($panel,0x111,[IntPtr]260,[IntPtr]1)) {throw 'Authored detach command failed'}
            Start-Sleep -Milliseconds 200
        } finally {$authoredFixture.Close();$authoredFixture.Dispose()}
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
        # Read the actual visible palm coordinate from the test recorder.
        # This works across different DPI and rendering speeds and checks the
        # real application's contact marker, not the synthetic click alone.
        $waveInputPath = Join-Path $privateRoot 'windows-wave-input.bin'
        $waveInput = Read-BaiMarker $waveInputPath 16
        $readyAge = [BitConverter]::ToInt32($waveInput,0)
        $x = [BitConverter]::ToInt32($waveInput,4)
        $y = [BitConverter]::ToInt32($waveInput,8)
        $radius = [BitConverter]::ToInt32($waveInput,12)
        $rect = New-Object BaiSmoke+Rect
        if (![BaiSmoke]::GetClientRect($pet,[ref]$rect)) {throw 'No pet geometry for native high-five'}
        if ($readyAge -lt 1450 -or $readyAge -gt 2700 -or $radius -lt 5 -or
            $x -lt 0 -or $y -lt 0 -or $x -ge $rect.right -or $y -ge $rect.bottom) {throw 'Invalid visible palm geometry'}
        $pt = [IntPtr](($y -shl 16) -bor $x)
        if (![BaiSmoke]::PostMessageW($pet,0x201,[IntPtr]1,$pt)) {throw 'High-five down failed'}
        Start-Sleep -Milliseconds 70
        if (![BaiSmoke]::PostMessageW($pet,0x202,[IntPtr]::Zero,$pt)) {throw 'High-five up failed'}
        $waveContactPath = Join-Path $privateRoot 'windows-wave-contact.bin'
        $waveContact = Read-BaiMarker $waveContactPath 16 40
        $contactAge = [BitConverter]::ToInt32($waveContact,0)
        if ($contactAge -lt $readyAge -or $contactAge -gt ($readyAge+750)) {throw "Unexpected actual contact time $contactAge ms"}
        Copy-Item -LiteralPath $waveInputPath -Destination (Join-Path $PSScriptRoot '../obj/windows-wave-input.bin')
        Copy-Item -LiteralPath $waveContactPath -Destination (Join-Path $PSScriptRoot '../obj/windows-wave-contact.bin')
        Write-Host "PASS - native Moon high-five accepted at $contactAge ms"
        # The new Moon greeting lasts 4.1s. Do not start the tour until
        # the actual native recorder has seen all four sections.
        Start-Sleep -Milliseconds 3300
        $wavePath = Join-Path $privateRoot 'windows-wave.bin'
        $wave = [IO.File]::ReadAllBytes($wavePath)
        if ($wave.Length -ne 12 -or [BitConverter]::ToUInt32($wave,0) -ne 15) {throw 'Incomplete native Moon greeting'}
        $waveStart = [BitConverter]::ToUInt32($wave,4)
        $waveEnd = [BitConverter]::ToUInt32($wave,8)
        $waveElapsed = [long]$waveEnd - [long]$waveStart
        if ($waveStart -le [BitConverter]::ToUInt32($life,4) -or $waveElapsed -lt 3500 -or $waveElapsed -gt 4600) {throw "Unexpected Moon greeting duration $waveElapsed ms"}
        Copy-Item -LiteralPath $wavePath -Destination (Join-Path $PSScriptRoot '../obj/windows-wave.bin')
        Write-Host "PASS - four Moon greeting phases, $waveElapsed ms of actual presentations"
        # Art-first opt-in stage: actual command and alpha-registered envelope.
        # The isolated CI test account may temporarily move its cursor for hover;
        # restore the original position immediately after the test.
        $atelierPath = Join-Path $privateRoot 'windows-atelier.bin'
        $oldCursor = New-Object BaiSmoke+Point
        [void][BaiSmoke]::GetCursorPos([ref]$oldCursor)
        try {
            if (![BaiSmoke]::PostMessageW($panel,0x111,[IntPtr]263,[IntPtr]1)) {throw 'Atelier command failed'}
            $art = Read-BaiMarker $atelierPath 36 250
            $x = [BitConverter]::ToInt32($art,20)
            $y = [BitConverter]::ToInt32($art,24)
            $ar = New-Object BaiSmoke+Rect
            if (![BaiSmoke]::GetWindowRect($pet,[ref]$ar)) {throw 'Atelier bounds missing'}
            if (![BaiSmoke]::SetCursorPos($ar.left+$x,$ar.top+$y)) {throw 'Atelier hover move failed'}
            Start-Sleep -Milliseconds 1650
            $art = Read-BaiMarker $atelierPath 36
            if ([BitConverter]::ToInt32($art,0) -lt 500 -or [BitConverter]::ToInt32($art,28) -ne 0) {throw 'Atelier actual hover did not notice or generated unsolicited invitation'}
            $x = [BitConverter]::ToInt32($art,20)
            $y = [BitConverter]::ToInt32($art,24)
            $pt = [IntPtr](($y -shl 16) -bor $x)
            if (![BaiSmoke]::SetCursorPos($ar.left+$x,$ar.top+$y)) {throw 'Atelier envelope move failed'}
            if (![BaiSmoke]::PostMessageW($pet,0x201,[IntPtr]1,$pt)) {throw 'Atelier envelope down failed'}
            Start-Sleep -Milliseconds 70
            if (![BaiSmoke]::PostMessageW($pet,0x202,[IntPtr]::Zero,$pt)) {throw 'Atelier envelope up failed'}
            Start-Sleep -Milliseconds 650
            $art=Read-BaiMarker $atelierPath 36
            if ([BitConverter]::ToInt32($art,28) -ne 1) {throw 'Atelier actual alpha envelope click not accepted'}
            if (![BaiSmoke]::PostMessageW($panel,0x111,[IntPtr]264,[IntPtr]1)) {throw 'Atelier pause failed'}
            Start-Sleep -Milliseconds 300
            $pause=Read-BaiMarker $atelierPath 36
            if ([BitConverter]::ToInt32($pause,12) -ne 1) {throw 'Atelier not paused'}
            Start-Sleep -Milliseconds 300
            $still=Read-BaiMarker $atelierPath 36
            if ([BitConverter]::ToInt32($still,0) -ne [BitConverter]::ToInt32($pause,0)) {throw 'Atelier pause moved'}
            if (![BaiSmoke]::PostMessageW($panel,0x111,[IntPtr]265,[IntPtr]1)) {throw 'Atelier reverse failed'}
            Start-Sleep -Milliseconds 250
            $rev=Read-BaiMarker $atelierPath 36
            if ([BitConverter]::ToInt32($rev,8) -ne -1) {throw 'Atelier reverse not active'}
            if (![BaiSmoke]::PostMessageW($panel,0x111,[IntPtr]266,[IntPtr]1)) {throw 'Atelier replay failed'}
            # Pointer clear prevents a fresh glance after the exact loop.
            [void][BaiSmoke]::SetCursorPos($ar.left,$ar.top)
            Start-Sleep -Milliseconds 14000
            $end=Read-BaiMarker $atelierPath 36
            if ([BitConverter]::ToInt32($end,0) -ne 0 -or [BitConverter]::ToInt32($end,4) -ne 0 -or
                [BitConverter]::ToInt32($end,28) -ne 1 -or ([BitConverter]::ToInt32($end,32) -band 31) -ne 31) {throw 'Atelier replay incomplete, unexpected extra invitation or non-neutral endpoint'}
            Copy-Item -LiteralPath $atelierPath -Destination (Join-Path $PSScriptRoot '../obj/windows-atelier.bin')
            if (![BaiSmoke]::PostMessageW($panel,0x111,[IntPtr]263,[IntPtr]1)) {throw 'Atelier exit failed'}
            Start-Sleep -Milliseconds 400
            if ([BaiSmoke]::Shape($pet) -ne 'portrait') {throw 'Atelier did not return to original portrait'}
            Write-Host 'PASS - native Atelier hover, explicit invitation, pause, reverse, complete replay and exit'
        } finally {[void][BaiSmoke]::SetCursorPos($oldCursor.x,$oldCursor.y)}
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
    # Exercise the shipping context-menu command and the real window path.
    Invoke-BaiCommand 211
    $rest = New-Object BaiSmoke+Rect
    $flight = New-Object BaiSmoke+Rect
    if (![BaiSmoke]::GetWindowRect($pet,[ref]$rest)) { throw 'No original chair' }
    if (![BaiSmoke]::PostMessageW($panel,0x111,[IntPtr]268,[IntPtr]1)) { throw 'No Moonlight command' }
    $firstX=$null; $firstY=$null
    $wide = $false
    $moved = $false
    for ($i=0;$i -lt 70;$i++) {
        Start-Sleep -Milliseconds 100
        if (![BaiSmoke]::GetWindowRect($pet,[ref]$flight)) {throw 'Moonlight window disappeared'}
        if (($flight.right-$flight.left) -gt ($flight.bottom-$flight.top)) {
            $wide = $true
            if ($null -eq $firstX) { $firstX = $flight.left; $firstY = $flight.top }
            if ([Math]::Abs($flight.left-$firstX) + [Math]::Abs($flight.top-$firstY) -gt 9) { $moved=$true }
        }
    }
    if (!$wide -or !$moved) { throw 'Expected animated Moonlight viewport' }
    if (![BaiSmoke]::PostMessageW($panel,0x111,[IntPtr]268,[IntPtr]1)) { throw 'No Moonlight return' }
    Start-Sleep -Milliseconds 700
    if (![BaiSmoke]::GetWindowRect($pet,[ref]$flight) -or $rest.left -ne $flight.left -or $rest.top -ne $flight.top -or $rest.right -ne $flight.right) {throw 'Moonlight changed saved chair'}
    Write-Host 'PASS - P23 native animated viewport and chair return'
    # Hit-test the shipping layered window itself. The star moves into an
    # otherwise transparent area. On acceptance it leaves that area again.
    $oldMouse = New-Object BaiSmoke+Point
    if (![BaiSmoke]::GetCursorPos([ref]$oldMouse)) {throw 'Missing native cursor'}
    try {
        if (![BaiSmoke]::PostMessageW($panel,0x111,[IntPtr]269,[IntPtr]1)) {throw 'No Starlight command'}
        Start-Sleep -Milliseconds 650
        if ([BaiSmoke]::Shape($pet) -ne 'wide' -or ![BaiSmoke]::GetWindowRect($pet,[ref]$flight)) {throw 'Missing Starlight window'}
        $width = $flight.right-$flight.left
        $height = $flight.bottom-$flight.top
        $x = [int]($width*.276)
        $y = [int]($height*.267)
        $sx = $flight.left+$x
        $sy = $flight.top+$y
        if (![BaiSmoke]::SetCursorPos($sx,$sy)) {throw 'Starlight cursor move failed'}
        Start-Sleep -Milliseconds 1950
        $hit = $false
        foreach ($dy in @(0,-3,3,-6,6)) {
            foreach ($dx in @(0,-3,3,-6,6)) {
                if ([BaiSmoke]::Hits($pet,$sx+$dx,$sy+$dy)) {
                    $hit=$true
                    $pt=[IntPtr]((($y+$dy) -shl 16) -bor ($x+$dx))
                    break
                }
            }
            if ($hit) {break}
        }
        if (!$hit) {throw "Star missing at handoff $sx,$sy in $width x $height"}
        if (![BaiSmoke]::PostMessageW($pet,0x201,[IntPtr]1,$pt)) {throw 'Star press failed'}
        Start-Sleep -Milliseconds 65
        if (![BaiSmoke]::PostMessageW($pet,0x202,[IntPtr]0,$pt)) {throw 'Star release failed'}
        Start-Sleep -Milliseconds 875
        if ([BaiSmoke]::Hits($pet,$sx+$dx,$sy+$dy)) {throw 'Starlight click did not release the star'}
        if (![BaiSmoke]::PostMessageW($panel,0x111,[IntPtr]269,[IntPtr]1)) {throw 'Starlight exit failed'}
        Start-Sleep -Milliseconds 660
        if (![BaiSmoke]::GetWindowRect($pet,[ref]$flight) -or $rest.left -ne $flight.left -or $rest.top -ne $flight.top -or $rest.right -ne $flight.right -or $rest.bottom -ne $flight.bottom) {throw 'P24 changed saved chair'}
        Write-Host 'PASS - Starlight native hover, star hit, release and original bounds'
    } finally {
        [void][BaiSmoke]::SetCursorPos($oldMouse.x,$oldMouse.y)
    }
    foreach ($cmd in @(106,212,214,215,213,213,210)) {Invoke-BaiCommand $cmd}
    # Native window anchor verification against an isolated dummy window.
    # Only geometry is read; no screen/window content is captured.
    Invoke-BaiCommand 211
    Add-Type -AssemblyName System.Windows.Forms
    $fixture = New-Object Windows.Forms.Form
    try {
        $fixture.Text = 'Bai Test Window'
        $fixture.StartPosition = [Windows.Forms.FormStartPosition]::Manual
        $wa = [Windows.Forms.Screen]::PrimaryScreen.WorkingArea
        $pr = New-Object BaiSmoke+Rect
        if (![BaiSmoke]::GetClientRect($pet,[ref]$pr)) {throw 'Missing native perch viewport'}
        $ph = $pr.bottom
        $artH = 0; $pad = 0
        for ($hh=130; $hh -le 960; $hh++) {
            $pp = [Math]::Max(8,[Math]::Floor($hh/30))
            if ($hh+2*$pp -eq $ph) {$artH=$hh;$pad=$pp;break}
        }
        if ($artH -eq 0) {throw 'Unexpected native perch portrait size'}
        $hip = [int]($pad+[Math]::Floor($artH*714/1000))
        $yt = [int]($wa.Top+$hip+38)
        if ($yt+145 -gt $wa.Bottom -or $wa.Width -lt 520) {throw 'Native test display too small for valid perch geometry'}
        $fixture.Bounds = [Drawing.Rectangle]::new($wa.Left+105,$yt,[Math]::Min(650,$wa.Width-220),[Math]::Min(245,$wa.Bottom-$yt-10))
        $fixture.Show();$fixture.Activate()
        for ($i=0;$i -lt 25 -and [BaiSmoke]::GetForegroundWindow() -ne $fixture.Handle;$i++){
            [void][BaiSmoke]::SetForegroundWindow($fixture.Handle)
            [Windows.Forms.Application]::DoEvents()
            Start-Sleep -Milliseconds 50
        }
        if ([BaiSmoke]::GetForegroundWindow() -ne $fixture.Handle) {throw 'Native perch fixture did not gain foreground'}
        if (![BaiSmoke]::PostMessageW($panel,0x111,[IntPtr]260,[IntPtr]1)) {throw 'Native perch command failed'}
        Start-Sleep -Milliseconds 650
        $p0=New-Object BaiSmoke+Rect;$w0=New-Object BaiSmoke+Rect
        if (![BaiSmoke]::GetWindowRect($pet,[ref]$p0) -or ![BaiSmoke]::GetWindowRect($fixture.Handle,[ref]$w0)) {throw 'Missing native window bounds'}
        if ([Math]::Abs($p0.top+$hip-$w0.top) -gt 3) {throw "Native window seat anchor mismatch: $($p0.top+$hip) vs $($w0.top)"}
        $fixture.Location=[Drawing.Point]::new($fixture.Left+35,$fixture.Top+22)
        [Windows.Forms.Application]::DoEvents();Start-Sleep -Milliseconds 550
        $p1=New-Object BaiSmoke+Rect;$w1=New-Object BaiSmoke+Rect
        if (![BaiSmoke]::GetWindowRect($pet,[ref]$p1) -or ![BaiSmoke]::GetWindowRect($fixture.Handle,[ref]$w1)) {throw 'Missing moved window bounds'}
        if ([Math]::Abs(($p1.top-$p0.top)-($w1.top-$w0.top)) -gt 3 -or [Math]::Abs(($p1.left-$p0.left)-($w1.left-$w0.left)) -gt 4) {throw 'Native window follow did not track fixture move'}
        $fixture.WindowState=[Windows.Forms.FormWindowState]::Minimized
        [Windows.Forms.Application]::DoEvents();Start-Sleep -Milliseconds 400
        $p2=New-Object BaiSmoke+Rect
        if (![BaiSmoke]::GetWindowRect($pet,[ref]$p2) -or [Math]::Abs($p2.left-$p1.left) -gt 4 -or [Math]::Abs($p2.top-$p1.top) -gt 4) {throw 'Native detach moved character unexpectedly'}
        Write-Host 'PASS - real window top perch, actual movement follow and minimize detach'
    } finally {$fixture.Close();$fixture.Dispose()}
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
    # Verify the opt-in startup pose, using the existing isolated profile.
    $prefPath = Join-Path $privateRoot 'BaiDesktopPreview\starlight.dat'
    if (Test-Path -LiteralPath $prefPath) {throw 'Starlight wrote a preference without opt-in'}
    foreach ($id in @(269,270)) {
        if (![BaiSmoke]::PostMessageW($panel,0x111,[IntPtr]$id,[IntPtr]1)) {throw 'Starlight preference command failed'}
        Start-Sleep -Milliseconds 500
    }
    $pref = [IO.File]::ReadAllBytes($prefPath)
    if ($pref.Length -ne 8 -or [BitConverter]::ToInt32($pref,4) -ne 1) {throw 'Opt-in did not persist'}
    if (![BaiSmoke]::PostMessageW($pet,0x10,[IntPtr]::Zero,[IntPtr]::Zero)) {throw "Close failed"}
    if (!$proc.WaitForExit(8000)) { throw "Timed out on clean exit" }
    if ($proc.ExitCode -ne 0) {throw "Exit code $($proc.ExitCode)"}
    foreach ($file in @("profile.dat","appearance.dat")){
        if (!(Test-Path -LiteralPath (Join-Path $privateRoot "BaiDesktopPreview\$file"))) {throw "Failed to save $file"}
    }
    Write-Host 'PASS - startup, controls, layered window, postures and clean shutdown'
    foreach ($wantWide in @($true,$false)) {
        $proc = Start-Process -FilePath (Join-Path $PSScriptRoot $program) -WorkingDirectory $privateRoot -PassThru
        for ($i=0; $i -lt 100; $i++){
            if ($proc.HasExited) { throw 'Exit during preference restart' }
            $pet = Find-BaiWindow 'Bai.Pet.1'
            if ([BaiSmoke]::IsWindowVisible($pet)) {break}
            Start-Sleep -Milliseconds 150
        }
        $shape = [BaiSmoke]::Shape($pet)
        if (($wantWide -and $shape -ne 'wide') -or (!$wantWide -and $shape -notin 'portrait','square')) {throw "Wrong shape after opt-in or restore: $shape"}
        if ($wantWide) {
            $panel = Find-BaiWindow 'Bai.Room.1'
            if (![BaiSmoke]::PostMessageW($panel,0x111,[IntPtr]269,[IntPtr]1)) {throw 'Restore classic failed'}
            Start-Sleep -Milliseconds 750
            $pref = [IO.File]::ReadAllBytes($prefPath)
            if ([BitConverter]::ToInt32($pref,4) -ne 0) {throw 'Classic startup was not restored'}
        }
        if (![BaiSmoke]::PostMessageW($pet,0x10,[IntPtr]0,[IntPtr]0) -or !$proc.WaitForExit(8000) -or $proc.ExitCode -ne 0) {throw 'Restart exit failed'}
    }
    Write-Host 'PASS - opt-in Starlight on relaunch and classic on second relaunch'
} finally {
    $env:LOCALAPPDATA = $previous
    if ($null -ne $proc -and !$proc.HasExited) { $proc.Kill(); [void]$proc.WaitForExit(3000) }
    if (Test-Path -LiteralPath $privateRoot) { Remove-Item -LiteralPath $privateRoot -Recurse -Force }
}
