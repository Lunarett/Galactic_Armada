
@echo off
setlocal EnableExtensions
title GalacticArmada - Full Rebuild

cd /d "%~dp0"

set "PROJECT_NAME=GalacticArmada"
set "PROJECT_FILE=%~dp0%PROJECT_NAME%.uproject"
set "BUILD_TARGET=%PROJECT_NAME%Editor"
set "PLATFORM=Win64"
set "CONFIGURATION=Development"

:: Verify project exists
if not exist "%PROJECT_FILE%" (
    echo [ERROR] Project file not found.
    goto :failed
)

:: Detect Unreal Engine installation
echo Detecting Unreal Engine installation...

set "ENGINE_ROOT="

for /f "usebackq delims=" %%i in (`powershell -NoProfile -Command "$v = (Get-Content '%PROJECT_FILE%' -Raw | ConvertFrom-Json).EngineAssociation; $p = (Get-ItemProperty 'HKCU:\Software\Epic Games\Unreal Engine\Builds' -ErrorAction SilentlyContinue).$v; if (-not $p) { $p = (Get-ItemProperty ('HKLM:\SOFTWARE\EpicGames\Unreal Engine\' + $v) -ErrorAction SilentlyContinue).InstalledDirectory }; if ($p) { Write-Output $p }"`) do set "ENGINE_ROOT=%%i"

if not defined ENGINE_ROOT (
    echo Could not automatically detect Unreal Engine.
    set /p "ENGINE_ROOT=Enter Unreal Engine root directory: "
)

set "BUILD_SCRIPT=%ENGINE_ROOT%\Engine\Build\BatchFiles\Build.bat"

if not exist "%BUILD_SCRIPT%" (
    echo [ERROR] Invalid Unreal Engine directory.
    goto :failed
)

echo Engine: %ENGINE_ROOT%

:: Step 1 - Clean generated files
echo.
echo [1/3] Cleaning generated files...

for %%D in (
    Binaries
    Intermediate
    DerivedDataCache
    .vs
) do (
    if exist "%%D" (
        echo Removing %%D...
        rmdir /s /q "%%D"
        if exist "%%D" goto :failed
    )
)

if exist "%PROJECT_NAME%.sln" (
    del /f /q "%PROJECT_NAME%.sln"
)

:: Step 2 - Generate Visual Studio project files
echo.
echo [2/3] Generating Visual Studio project files...

call "%BUILD_SCRIPT%" ^
    -ProjectFiles ^
    -Project="%PROJECT_FILE%" ^
    -Game ^
    -Engine ^
    -Progress

if errorlevel 1 goto :failed

:: Step 3 - Build project
echo.
echo [3/3] Building %BUILD_TARGET%...

call "%BUILD_SCRIPT%" ^
    %BUILD_TARGET% ^
    %PLATFORM% ^
    %CONFIGURATION% ^
    -Project="%PROJECT_FILE%" ^
    -WaitMutex

if errorlevel 1 goto :failed

echo.
echo ========================================
echo       BUILD COMPLETED SUCCESSFULLY
echo ========================================
pause
exit /b 0

:failed
echo.
echo ========================================
echo              BUILD FAILED
echo ========================================
pause
exit /b 1