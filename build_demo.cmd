@echo off
rem Build the Demo host together with the DLL it imports.
rem Usage: build_demo.cmd [x64|ARM64|Win32] [Release|Debug]   (defaults: ARM64 Release)
rem HMEDITOR_MSBUILD_PROPS, if set, is appended to the msbuild command line
rem ( CI uses it to pin the toolset the runner image actually has ).
setlocal
set "PLAT=%~1"
if not defined PLAT set "PLAT=ARM64"
set "CONFIG=%~2"
if not defined CONFIG set "CONFIG=Release"
cd /d "%~dp0"

set "MSBUILD="
for /f "usebackq tokens=*" %%i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.Component.MSBuild -find MSBuild\**\Bin\MSBuild.exe 2^>nul`) do set "MSBUILD=%%i"
if not defined MSBUILD (
    echo HMEditor: BUILD FAIL - MSBuild not found via vswhere
    exit /b 100
)

echo HMEditor: MSBuild = %MSBUILD%
"%MSBUILD%" hmeditor.sln /t:hmeditor;Demo /p:Configuration=%CONFIG% /p:Platform=%PLAT% /nr:false /v:m %HMEDITOR_MSBUILD_PROPS% > build_demo.log 2>&1
if errorlevel 1 (
    echo HMEditor: BUILD FAIL - see build_demo.log
    echo HMEditor: ---- last 80 lines of build_demo.log follow - the CI console is public, the artifact is not ----
    powershell -NoProfile -Command "Get-Content build_demo.log -Tail 80"
    echo HMEditor: ---- end of build_demo.log tail ----
    echo HMEditor: ---- toolsets installed under this VS ----
    powershell -NoProfile -Command "$vs = Split-Path (Split-Path (Split-Path (Split-Path $env:MSBUILD))); Get-ChildItem (Join-Path $vs 'VC\Tools\MSVC') -Name"
    exit /b 100
)
echo HMEditor: BUILD OK - Demo %PLAT% %CONFIG% in %PLAT%\%CONFIG%\
