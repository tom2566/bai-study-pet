# Windows x64, Zig 0.14.1. CPU rendering is the default path in both builds.
param([string]$Zig='zig.exe',[string]$Python='python',[switch]$Pack,[switch]$Gpu)
$ErrorActionPreference='Stop'
Push-Location $PSScriptRoot
try {
    & .\tools\version.ps1 -Mode Generate -Root .
    $rc = 'app.rc'
    if ($Pack) {
        & $Python tools/pack_assets.py --output obj/packed.rc
        if ($LASTEXITCODE) { throw 'Packing failed' }
        $rc = 'obj/packed.rc'
    }
    & $Zig rc /i . /fo obj\bai.res $rc
    if ($LASTEXITCODE) { throw 'Resource compilation failed' }
    $libs = @('-luser32','-lcomctl32','-lgdi32','-lgdiplus','-lshlwapi','-lshell32',
              '-lole32','-ladvapi32','-lcrypt32','-lwinhttp')
    $flags = @('-std=c++17','-O2','-fno-exceptions','-fno-rtti','-fno-threadsafe-statics',
               '-fno-strict-aliasing','-s','-Wl,--subsystem,windows')
    if ($Gpu) {
        & $Zig c++ @flags -DBAI_STAR_GPU src/bai.cpp src/star_gpu.cpp obj/bai.res -o Bai.exe @libs -ld3d11 -ld3dcompiler_47 -ldxgi
    } else {
        & $Zig cc @flags src/bai.cpp obj/bai.res -o Bai.exe @libs
    }
    if ($LASTEXITCODE) { throw 'Link failed' }
    & .\tools\version.ps1 -Mode Verify -Root .
} finally {
    Pop-Location
}
