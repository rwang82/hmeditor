@echo off
rem Regression entry point: build the DLL + the regression project, then run
rem the automated regression harness. Exit code = number of failed cases
rem (0 = all green). Run this after every bug fix / feature lands, and
rem before & after large mechanical churn (renames, tree reshuffles).
setlocal
rem optional environment: HMEDITOR_MSBUILD_PROPS - extra msbuild properties appended verbatim
rem   ( CI uses it to pin the toolset the runner image actually has, e.g.
rem   "/p:PlatformToolset=v143" )
rem optional arguments: platform (ARM64 (default), Win32 or x64) and
rem configuration (Release (default) or Debug). Run the Debug gate as well
rem for changes touching destruction / observer lifetimes: Release lets UB
rem slip through that the Debug asserts catch.
set "PLAT=%~1"
if not defined PLAT set "PLAT=ARM64"
set "CONFIG=%~2"
if not defined CONFIG set "CONFIG=Release"
cd /d "%~dp0"

set "MSBUILD="
for /f "usebackq tokens=*" %%i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.Component.MSBuild -find MSBuild\**\Bin\MSBuild.exe 2^>nul`) do set "MSBUILD=%%i"
if not defined MSBUILD (
    echo HMEditor: REGRESS harness FAIL - MSBuild not found via vswhere
    exit /b 100
)

rem serial + no node reuse: parallel/lingering cl.exe and msbuild nodes
rem exhausted PCH virtual memory in the VM (C3859/C1076).
rem Build ONLY the two projects the regression needs - unrelated host
rem samples (Demo/Sample/...) must not be able to fail the gate.
"%MSBUILD%" hmeditor.sln /t:hmeditor;HMEditorRegression /p:Configuration=%CONFIG% /p:Platform=%PLAT% /nr:false /v:m %HMEDITOR_MSBUILD_PROPS% > regression.log 2>&1
if errorlevel 1 (
    echo HMEditor: REGRESS harness FAIL - build error, see regression.log
    echo HMEditor: ---- last 60 lines of regression.log follow - the CI console is public, the artifact is not ----
    powershell -NoProfile -Command "Get-Content regression.log -Tail 60"
    echo HMEditor: ---- end of regression.log tail ----
    exit /b 100
)

echo HMEditor: REGRESS run begin (platform %PLAT%, %CONFIG%)
echo HMEditor: MSBuild = %MSBUILD%
set "EXEPATH=%CONFIG%\HMEditorRegression.exe"
if not "%PLAT%"=="Win32" set "EXEPATH=%PLAT%\%CONFIG%\HMEditorRegression.exe"
rem run the harness with output to BOTH the console and regression.log
%EXEPATH% > regression_run.tmp 2>&1
set "RETCODE=%errorlevel%"
type regression_run.tmp
type regression_run.tmp >> regression.log
del regression_run.tmp
if "%RETCODE%"=="0" (
    echo HMEditor: REGRESS ALL GREEN ^(exit code 0^)
) else (
    echo HMEditor: REGRESS FAILED: %RETCODE% case^(s^) failed, full output in regression.log
)
exit /b %RETCODE%
