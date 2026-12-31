# Windows x64 release smoke. Only test-process HWNDs are targeted. No global cursor/input.
param(
    [string]$Exe = (Join-Path $PSScriptRoot '..\Bai.exe'),
    [string]$Scratch = [IO.Path]::GetTempPath(),
    [ValidateRange(2,7200)][int]$Seconds = 12,
    [switch]$CheckMigration,
    [switch]$SampleGpu,
    [switch]$KeepTestFiles
)
$ErrorActionPreference='Stop'
Set-StrictMode -Version Latest
if (![Environment]::Is64BitProcess) {throw 'Use 64-bit PowerShell.'}
if (!('BaiReleaseCheck' -as [type])) {
Add-Type -TypeDefinition @'
using System;
using System.Runtime.InteropServices;
public static class BaiReleaseCheck {
  [StructLayout(LayoutKind.Sequential)] public struct Box {
    public int l,t,r,b;
    public int Width {get{return r-l;}}
    public int Height {get{return b-t;}}
  }
  [DllImport("user32.dll", CharSet=CharSet.Unicode)]
  static extern IntPtr FindWindowW(string type, string caption);
  [DllImport("user32.dll")] static extern uint GetWindowThreadProcessId(IntPtr hwnd, out uint pid);
  [DllImport("user32.dll")] static extern bool GetWindowRect(IntPtr hwnd, out Box rect);
  [DllImport("user32.dll")] static extern IntPtr MonitorFromWindow(IntPtr hwnd, uint flags);
  [DllImport("user32.dll")] public static extern bool IsWindowVisible(IntPtr hwnd);
  [DllImport("user32.dll")] public static extern uint GetDpiForWindow(IntPtr hwnd);
  [DllImport("user32.dll")] public static extern IntPtr SetThreadDpiAwarenessContext(IntPtr dpi);
  [DllImport("user32.dll")] public static extern IntPtr GetDlgItem(IntPtr hwnd,int id);
  [DllImport("user32.dll",EntryPoint="GetWindowLongPtrW")]
  public static extern IntPtr Style(IntPtr hwnd,int field);
  [DllImport("user32.dll",EntryPoint="SendMessageTimeoutW",ExactSpelling=true)]
  static extern IntPtr Send(IntPtr hwnd,uint msg,IntPtr w,IntPtr l,uint flags,uint ms,out IntPtr result);
  [DllImport("user32.dll",EntryPoint="SendMessageTimeoutW",ExactSpelling=true,CharSet=CharSet.Unicode)]
  static extern IntPtr Text(IntPtr hwnd,uint msg,IntPtr w,string l,uint flags,uint ms,out IntPtr result);
  [DllImport("user32.dll",ExactSpelling=true)]
  static extern bool PostMessageW(IntPtr hwnd,uint msg,IntPtr w,IntPtr l);
  public static IntPtr Find(string cls){return FindWindowW(cls,null);}
  public static bool Own(IntPtr hwnd, int pid) {
    uint actual; return hwnd!=IntPtr.Zero && GetWindowThreadProcessId(hwnd,out actual)!=0 && actual==pid;
  }
  public static Box Bounds(IntPtr hwnd) {
    Box box;
    if (!GetWindowRect(hwnd,out box) || MonitorFromWindow(hwnd,0)==IntPtr.Zero)
      throw new Exception("Offscreen or unavailable");
    return box;
  }
  public static long Msg(int pid,IntPtr h,uint msg,int w,int l) {
    IntPtr result;
    if (!Own(h,pid) || Send(h,msg,(IntPtr)w,(IntPtr)l,2,5000,out result)==IntPtr.Zero)
      throw new Exception("Test window unavailable or not responding");
    return result.ToInt64();
  }
  public static void Set(int pid,IntPtr owner,int id,string value) {
    IntPtr result,edit=GetDlgItem(owner,id);
    if (!Own(edit,pid) || Text(edit,12,IntPtr.Zero,value,2,5000,out result)==IntPtr.Zero || result==IntPtr.Zero)
      throw new Exception("Failed to populate control " + id);
  }
  public static void Close(int pid,IntPtr h) {
    if (!Own(h,pid) || !PostMessageW(h,16,IntPtr.Zero,IntPtr.Zero))
      throw new Exception("Cannot close test pet");
  }
}
'@
}
function Start-BaiTest([bool]$Wide) {
    if ([BaiReleaseCheck]::Find('Bai.Pet.4') -ne [IntPtr]::Zero) {throw 'Existing Bai 4 window. Test left it untouched.'}
    $info=[Diagnostics.ProcessStartInfo]::new($copy)
    $info.UseShellExecute=$false
    $info.WorkingDirectory=$temp
    $info.EnvironmentVariables['LOCALAPPDATA']=$temp
    $clock=[Diagnostics.Stopwatch]::StartNew()
    $script:proc=[Diagnostics.Process]::Start($info)
    do {
        if ($proc.HasExited) {throw "Process exited during startup ($($proc.ExitCode))"}
        $script:pet=[BaiReleaseCheck]::Find('Bai.Pet.4')
        $script:panel=[BaiReleaseCheck]::Find('Bai.Room.4')
        $tip=[BaiReleaseCheck]::Find('Bai.Talk.4')
        if ([BaiReleaseCheck]::Own($pet,$proc.Id) -and [BaiReleaseCheck]::Own($panel,$proc.Id) -and
            [BaiReleaseCheck]::Own($tip,$proc.Id) -and [BaiReleaseCheck]::IsWindowVisible($pet)) {break}
        if ($clock.ElapsedMilliseconds -gt 15000) {throw 'Missing released pet window'}
        Start-Sleep -Milliseconds 35
    } while ($true)
    $rect=[BaiReleaseCheck]::Bounds($pet)
    if (($rect.Width -gt $rect.Height) -ne $Wide) {throw "Unexpected startup pose $($rect.Width)x$($rect.Height)"}
    if (([BaiReleaseCheck]::Style($pet,-20).ToInt64() -band 0x80000) -eq 0) {throw 'No WS_EX_LAYERED'}
    Write-Host "Window $($rect.Width)x$($rect.Height), DPI $([BaiReleaseCheck]::GetDpiForWindow($pet)), visible within $($clock.ElapsedMilliseconds) ms"
}
function Stop-BaiTest {
    [BaiReleaseCheck]::Close($proc.Id,$pet)
    if (!$proc.WaitForExit(8000) -or $proc.ExitCode -ne 0) {throw 'Clean exit failed'}
    $proc.Dispose()
    $script:proc=$null
}
function Invoke-BaiAction([int]$id,[int]$wait=140) {
    [void][BaiReleaseCheck]::Msg($proc.Id,$panel,273,$id,1)
    Start-Sleep -Milliseconds $wait
    if ($proc.HasExited) {throw "Unexpected exit after $id"}
}
function Assert-BaiFileInt([string]$name,[int]$offset,[int]$expected) {
    $data=[IO.File]::ReadAllBytes((Join-Path $profileDir $name))
    if ([BitConverter]::ToInt32($data,$offset) -ne $expected) {throw "Wrong saved field at $name+$offset"}
}
function Measure-BaiIdle {
    Start-Sleep -Milliseconds 950
    $proc.Refresh()
    $timer=[Diagnostics.Stopwatch]::StartNew()
    $time=$proc.TotalProcessorTime
    $low=$high=$proc.WorkingSet64
    $before=$proc.PrivateMemorySize64
    $gpu=@()
    $sample=[bool]$SampleGpu
    $nextGpu=0
    do {
        Start-Sleep -Milliseconds 1000
        $proc.Refresh()
        if ($proc.HasExited) {throw 'Exit during idle'}
        [void][BaiReleaseCheck]::Msg($proc.Id,$pet,0,0,0)
        $low=[Math]::Min($low,$proc.WorkingSet64)
        $high=[Math]::Max($high,$proc.WorkingSet64)
        if ($sample -and $timer.Elapsed.TotalSeconds -ge $nextGpu) {
            try {
                $engines=@(Get-CimInstance -ClassName Win32_PerfFormattedData_GPUPerformanceCounters_GPUEngine -Filter "Name LIKE 'pid_$($proc.Id)_%'" -ErrorAction Stop | Where-Object { $_.Name.StartsWith("pid_$($proc.Id)_") })
                if ($engines.Count) { $gpu+=($engines | Measure-Object -Property UtilizationPercentage -Maximum).Maximum }
            } catch { $sample=$false; Write-Host 'GPU counters unavailable' }
            $nextGpu=$timer.Elapsed.TotalSeconds+4
        }
    } while ($timer.Elapsed.TotalSeconds -lt $Seconds)
    $cpu=($proc.TotalProcessorTime-$time).TotalSeconds
    $secondsReal=$timer.Elapsed.TotalSeconds
    [PSCustomObject]@{
        Seconds=[Math]::Round($secondsReal,2)
        LogicalCPUs=[Environment]::ProcessorCount
        CPU_SystemPercent=[Math]::Round(100*$cpu/$secondsReal/[Environment]::ProcessorCount,3)
        CPU_SingleCorePercent=[Math]::Round(100*$cpu/$secondsReal,2)
        IdleWorkingSetMinMiB=[Math]::Round($low/1MB,2)
        IdleWorkingSetMaxMiB=[Math]::Round($high/1MB,2)
        IdlePrivateDeltaMiB=[Math]::Round(($proc.PrivateMemorySize64-$before)/1MB,2)
        ProcessGpuSamples=$gpu.Count
        PeakProcessEnginePercent=if ($gpu.Count) {($gpu|Measure-Object -Maximum).Maximum} else {'n/a'}
        Dpi=[BaiReleaseCheck]::GetDpiForWindow($pet)
    }
}
$exePath=(Resolve-Path -LiteralPath $Exe).Path
$root=(Resolve-Path -LiteralPath $Scratch).Path
$temp=Join-Path $root ('bai-release-'+[Guid]::NewGuid().ToString('N'))
[void](New-Item -ItemType Directory -Path $temp)
$copy=Join-Path $temp 'Bai.exe'
$profileDir=Join-Path $temp 'BaiDesktop4'
$profilePath=Join-Path $profileDir 'profile.dat'
$proc=$null
$previousDpi=[BaiReleaseCheck]::SetThreadDpiAwarenessContext([IntPtr](-4))
try {
    Copy-Item -LiteralPath $exePath -Destination $copy
    Start-BaiTest $true
    Measure-BaiIdle
    $initial=[BaiReleaseCheck]::Bounds($pet)
    $corner=(($initial.t+1) -shl 16) -bor (($initial.l+1) -band 65535)
    if ([BaiReleaseCheck]::Msg($proc.Id,$pet,132,0,$corner) -ne -1) {throw 'Transparent corner is interactive'}
    [void][BaiReleaseCheck]::Msg($proc.Id,$pet,522,(120 -shl 16),0)
    if ([BaiReleaseCheck]::Bounds($pet).Height -le $initial.Height) {throw 'Wheel zoom-in failed'}
    [void][BaiReleaseCheck]::Msg($proc.Id,$pet,522,(-120 -shl 16),0)
    if ([BaiReleaseCheck]::Bounds($pet).Height -ne $initial.Height) {throw 'Wheel zoom-out failed'}
    foreach ($sceneId in 268,269) {
        Invoke-BaiAction $sceneId 520
        $wide=[BaiReleaseCheck]::Bounds($pet)
        if ($wide.Width -ne $initial.Width -or $wide.Height -ne $initial.Height) {throw 'Wide scene switch resized the window'}
    }
    Invoke-BaiAction 269
    Assert-BaiFileInt 'starlight.dat' 4 0
    foreach ($id in 110,111,190,212,214,215,211) {
        Invoke-BaiAction $id 340
        $r=[BaiReleaseCheck]::Bounds($pet)
        if (($id -eq 212 -and $r.Width -ne $r.Height) -or
            ($id -in 214,215 -and $r.Width -le $r.Height) -or
            ($id -eq 211 -and $r.Width -ge $r.Height)) {throw "Pose $id has unexpected dimensions"}
    }
    Assert-BaiFileInt 'appearance.dat' 4 1
    [BaiReleaseCheck]::Set($proc.Id,$panel,150,'17')
    Invoke-BaiAction 140
    Assert-BaiFileInt 'profile.dat' 36 17
    Assert-BaiFileInt 'profile.dat' 3436 1
    # Deny replacement once. The old profile must remain byte-exact.
    $hash=(Get-FileHash -LiteralPath $profilePath).Hash
    $guard=[IO.File]::Open($profilePath,[IO.FileMode]::Open,[IO.FileAccess]::Read,[IO.FileShare]::Read)
    try {
        [BaiReleaseCheck]::Set($proc.Id,$panel,150,'23')
        Invoke-BaiAction 140
        if ((Get-FileHash -LiteralPath $profilePath).Hash -ne $hash) {throw 'Profile changed while locked'}
    } finally {$guard.Dispose()}
    Invoke-BaiAction 140
    Assert-BaiFileInt 'profile.dat' 36 23
    Invoke-BaiAction 116
    Assert-BaiFileInt 'profile.dat' 3540 1
    Assert-BaiFileInt 'profile.dat' 3548 1380000
    Invoke-BaiAction 116
    $paused=[BitConverter]::ToInt32([IO.File]::ReadAllBytes($profilePath),3544)
    if ($paused -le 0 -or $paused -gt 1380000) {throw 'Bad paused checkpoint'}
    Stop-BaiTest
    if ($CheckMigration) {
        $old=Join-Path $temp 'BaiDesktopPreview'
        Move-Item -LiteralPath $profileDir -Destination $old
        $oldHash=(Get-FileHash -LiteralPath (Join-Path $old 'profile.dat')).Hash
    }
    Start-BaiTest $false
    Assert-BaiFileInt 'profile.dat' 36 23
    Assert-BaiFileInt 'profile.dat' 3544 $paused
    # Restored timer must be paused. Resuming should decrease the checkpoint.
    Invoke-BaiAction 116 550
    Invoke-BaiAction 116
    if ([BitConverter]::ToInt32([IO.File]::ReadAllBytes($profilePath),3544) -ge $paused) {throw 'Resumed time did not advance'}
    Invoke-BaiAction 117
    Assert-BaiFileInt 'profile.dat' 3540 0
    foreach ($id in 269,270) {Invoke-BaiAction $id}
    Assert-BaiFileInt 'starlight.dat' 4 1
    Stop-BaiTest
    Start-BaiTest $true
    Stop-BaiTest
    if ($CheckMigration -and ((Get-FileHash -LiteralPath (Join-Path $old 'profile.dat')).Hash -ne $oldHash)) {throw 'Legacy profile mutated'}
    Write-Host "PASS release startup, idle, wheel, transparent hit, 3 outfits, 4 poses, settings, locked save, timer restart, clean exit. Migration=$CheckMigration"
} finally {
    if ($previousDpi -ne [IntPtr]::Zero) {[void][BaiReleaseCheck]::SetThreadDpiAwarenessContext($previousDpi)}
    if ($null -ne $proc -and !$proc.HasExited) {
        $proc.Kill()
        [void]$proc.WaitForExit(5000)
    }
    if ($KeepTestFiles) {Write-Host "Test profile: $temp"}
    elseif ((Split-Path -Parent (Resolve-Path -LiteralPath $temp).Path) -eq $root.TrimEnd('\') -and
            (Split-Path -Leaf $temp) -match '^bai-release-[0-9a-f]{32}$') {
        Remove-Item -LiteralPath $temp -Recurse -Force
    }
}
