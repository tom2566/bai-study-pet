@echo off
setlocal
cd /d "%~dp0"
where cl.exe >nul 2>nul || goto :tools
where rc.exe >nul 2>nul || goto :tools
if /i not "%VSCMD_ARG_TGT_ARCH%"=="x64" goto :tools
if not exist obj mkdir obj
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "tools\version.ps1" -Mode Generate -Root "." || exit /b 1
set "BAI_RC=app.rc"
if "%BAI_PACK%"=="1" (
  python tools\pack_assets.py --output obj\packed.rc || exit /b 1
  set "BAI_RC=obj\packed.rc"
)
rc /nologo /i . /fo "obj\bai.res" "%BAI_RC%" || exit /b 1
cl /nologo /std:c++17 /utf-8 /O2 /GS /MT /EHsc /c /Fo:obj\star_gpu.obj src\star_gpu.cpp || exit /b 1
cl /nologo /std:c++17 /DBAI_STAR_GPU /utf-8 /O2 /GS /MT /EHsc /Fe:Bai.exe /Fo:obj\bai.obj src\bai.cpp obj\star_gpu.obj obj\bai.res /link /SUBSYSTEM:WINDOWS /MACHINE:X64 /MANIFEST:NO /DYNAMICBASE /NXCOMPAT kernel32.lib user32.lib comctl32.lib gdi32.lib gdiplus.lib shlwapi.lib shell32.lib ole32.lib advapi32.lib crypt32.lib winhttp.lib || exit /b 1
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "tools\version.ps1" -Mode Verify -Root "." || exit /b 1
echo Created Bai.exe
exit /b 0
:tools
echo Run build.cmd in an x64 Native Tools Command Prompt for Visual Studio with the C++ workload and Windows SDK installed.
exit /b 2
