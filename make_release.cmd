@echo off
rem Build x64 and ARM64 Release and pack the runnable demo under dist\:
rem   dist\hmeditor-demo-<VERSION>-<arch>.zip = Demo.exe + hmeditor.dll + Image\ + docs
rem Requires Visual Studio with the C++ desktop workload ( vswhere finds it ).
setlocal
cd /d "%~dp0"
set "VERSION="
set /p VERSION=<VERSION 2>nul
if not defined VERSION set "VERSION=0.0.0"

for %%P in (x64 ARM64) do (
    call build_demo.cmd %%P Release
    if errorlevel 1 (
        echo HMEditor: RELEASE FAIL - %%P build failed
        exit /b 1
    )
)

if not exist dist mkdir dist
for %%P in (x64 ARM64) do (
    call :pack %%P
    if errorlevel 1 (
        echo HMEditor: RELEASE FAIL - packing %%P failed
        exit /b 1
    )
)
copy /y doc\images\demo-chat.png dist\ >nul
powershell -NoProfile -Command "Get-ChildItem dist -Directory | ForEach-Object { Compress-Archive -Path $_.FullName -DestinationPath ($_.FullName + '.zip') -Force }"
dir /b dist
echo HMEditor: RELEASE OK - dist\hmeditor-demo-%VERSION%-{x64,ARM64}.zip
exit /b 0

:pack
set "OUT=dist\hmeditor-demo-%VERSION%-%~1"
rem A just-deleted directory can stay unavailable for a moment on a network
rem share ( SMB stale handle after a quick delete / recreate ), so retry.
if exist "%OUT%" rmdir /s /q "%OUT%"
set /a TRIES=0
:mk
mkdir "%OUT%" 2>nul
if exist "%OUT%" goto packed
set /a TRIES+=1
if %TRIES% geq 10 (
    echo HMEditor: cannot create %OUT%
    exit /b 1
)
ping -n 2 127.0.0.1 >nul
goto mk
:packed
echo HMEditor: packing %~1 -^> %OUT%
copy /y "%~1\Release\Demo.exe" "%OUT%\"
if errorlevel 1 (
    echo HMEditor: Demo.exe copy failed
    exit /b 1
)
copy /y "%~1\Release\hmeditor.dll" "%OUT%\"
if errorlevel 1 (
    echo HMEditor: hmeditor.dll copy failed
    exit /b 1
)
rem only what the demo loads at runtime ( the output Image\ also holds
rem untracked test fixtures, some with non-ASCII names )
mkdir "%OUT%\Image" 2>nul
for %%F in (SCrollBarPic.png _7cpt.bmp baiqiu.gIf) do copy /y "Release\Image\%%F" "%OUT%\Image\" >nul
for %%F in (README.md README.zh-CN.md LICENSE) do copy /y "%%F" "%OUT%\" >nul
> "%OUT%\HOW-TO-RUN.txt" (
    echo HMEditor demo %VERSION% - %~1 build
    echo.
    echo Run Demo.exe. Keep hmeditor.dll and the Image\ folder next to it.
    echo x64   : Intel / AMD PCs, x64 VMs
    echo ARM64 : Windows on ARM (Snapdragon, Parallels on Apple Silicon)
    echo.
    echo Type in the box at the bottom, Enter sends, Shift+Enter is a line feed.
    echo The toolbar inserts a picture, an animated GIF, a hyperlink or an
    echo @mention chip; the demo's transcript above is host code, the DLL is
    echo only the input box - see README.md.
)
exit /b 0
