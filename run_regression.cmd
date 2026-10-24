@echo off
rem Regression entry point: full rebuild of the solution, then run the
rem automated regression harness. Exit code = number of failed cases
rem (0 = all green). Run this after every bug fix / feature lands, and
rem before & after large mechanical churn (renames, tree reshuffles).
setlocal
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
"%MSBUILD%" HMEditor.sln /t:HMEditor;HMEditorRegression /p:Configuration=Release /p:Platform=Win32 /nr:false /v:m > regression.log 2>&1
if errorlevel 1 (
    echo HMEditor: REGRESS harness FAIL - build error, see regression.log
    exit /b 100
)

echo HMEditor: REGRESS run begin
Release\HMEditorRegression.exe >> regression.log 2>&1
set "RETCODE=%errorlevel%"
echo HMEditor: REGRESS run end (exit code %RETCODE%, full output in regression.log)
exit /b %RETCODE%
