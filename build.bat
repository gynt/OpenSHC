@echo off
setlocal EnableDelayedExpansion

:: --------------------------------------------
:: Usage: build.bat [--wrap-quiet] <Preset> [Target] [configure options...]
::
:: Options after the preset (any argument starting with "-") go to the configure step, e.g.
::   build.bat Release -B build-Release800 -DOPENSHC_MAP_SIZE=800
:: With -B the build runs in that folder instead of the preset's.
:: The options are taken from %* rather than %1..%9, which cmd splits at "=".
:: An option value cannot contain spaces.
:: --------------------------------------------

set "ARGS=%*"

:: --------------------------------------------
:: Optional wrapper arguments
:: --------------------------------------------
if /i "%~1"=="--wrap-quiet" (
    set "WRAP_QUIET=1"
    set "ARGS=!ARGS:*--wrap-quiet=!"
    shift
)

:: --- Validate preset parameter (required) ---
if "%~1"=="" (
    if not defined WRAP_QUIET (
        echo [ERROR] Preset not specified.
        echo Usage: %~nx0 [--wrap-quiet] ^<Preset^> [Target] [configure options...]
        echo   ^<Preset^>  : Required. The CMake configure/build preset to use.
        echo   [Target]  : Optional. The specific target to build. If omitted, the default target will be built.
        echo   [options] : Optional. Passed to the configure step, e.g. -B build-Release800 -DOPENSHC_MAP_SIZE=800.
        echo               With -B the build runs in that folder.
    )
    exit /b 1
)

set "PRESET=%~1"

:: --- Split what follows the preset into the target and the configure options ---
set "REST=!ARGS:*%PRESET%=!"
:: a quoted preset leaves its closing quote behind; quotes are of no use without spaces
if defined REST set "REST=!REST:"=!"
set "TARGET="
set "CONFIGURE_ARGS="
set "BUILD_DIR="
set "NEXT_IS_BUILD_DIR="
:parseArgs
set "TOKEN="
set "CURRENT=!REST!"
set "REST="
for /f "tokens=1*" %%a in ("!CURRENT!") do (
    set "TOKEN=%%a"
    set "REST=%%b"
)
if not defined TOKEN goto parsedArgs
if defined NEXT_IS_BUILD_DIR (
    set "BUILD_DIR=!TOKEN!"
    set "NEXT_IS_BUILD_DIR="
    set "CONFIGURE_ARGS=!CONFIGURE_ARGS! !TOKEN!"
) else if "!TOKEN!"=="-B" (
    set "NEXT_IS_BUILD_DIR=1"
    set "CONFIGURE_ARGS=!CONFIGURE_ARGS! !TOKEN!"
) else if "!TOKEN:~0,2!"=="-B" (
    set "BUILD_DIR=!TOKEN:~2!"
    set "CONFIGURE_ARGS=!CONFIGURE_ARGS! !TOKEN!"
) else if "!TOKEN:~0,1!"=="-" (
    set "CONFIGURE_ARGS=!CONFIGURE_ARGS! !TOKEN!"
) else if not defined TARGET (
    set "TARGET=!TOKEN!"
) else (
    set "CONFIGURE_ARGS=!CONFIGURE_ARGS! !TOKEN!"
)
goto parseArgs
:parsedArgs

:: --- Give this worktree its own PDB server ---
:: mspdbsrv.exe is a per-user singleton keyed on _MSPDBSRV_ENDPOINT_, and every worktree
:: carries its own copy of the toolchain. Sharing one endpoint across worktrees makes
:: cl.exe talk to whichever copy started first and fail with
::   fatal error C1090: PDB API call failed, error code '23'
if not defined _MSPDBSRV_ENDPOINT_ (
    for %%I in ("%~dp0.") do set "_MSPDBSRV_ENDPOINT_=openshc_%%~nxI"
)

:: --- Kill this worktree's mspdbsrv.exe if it's running ---
:: Only ours: killing every instance by image name takes down the PDB server of any other
:: worktree that is building at the same time, which fails their build with C1090.
powershell -NoProfile -Command ^
    "Get-Process mspdbsrv -ErrorAction SilentlyContinue | Where-Object { $_.Path -like '%~dp0*' } | Stop-Process -Force -ErrorAction SilentlyContinue" >nul 2>&1

:: --- Run cmake configure using preset ---
if not defined WRAP_QUIET echo [INFO] Configuring with preset "%PRESET%"!CONFIGURE_ARGS!...
call .\cmakew --preset "%PRESET%"!CONFIGURE_ARGS!
if errorlevel 1 (
    if not defined WRAP_QUIET echo [ERROR] CMake configure failed for preset "%PRESET%".
    exit /b 1
)

:: --- Run cmake build using preset, or in the folder given with -B ---
:: A build preset always builds in its configure preset's folder, so a folder from -B is built
:: directly, with the toolchain environment the build presets would have set.
if defined BUILD_DIR (
    call :setToolchainEnvironment
    set "BUILD_ARGS="!BUILD_DIR!""
    set "BUILD_NAME=folder "!BUILD_DIR!""
) else (
    set "BUILD_ARGS=--preset "%PRESET%""
    set "BUILD_NAME=preset "%PRESET%""
)
if "%TARGET%"=="" (
    if not defined WRAP_QUIET echo [INFO] Building !BUILD_NAME! with default target...
    call .\cmakew --build !BUILD_ARGS!
    if errorlevel 1 (
        if not defined WRAP_QUIET echo [ERROR] CMake build failed for !BUILD_NAME!.
        exit /b 1
    )
    if not defined WRAP_QUIET echo Build completed successfully for !BUILD_NAME!.
) else (
    if not defined WRAP_QUIET echo [INFO] Building !BUILD_NAME! with target "%TARGET%"...
    call .\cmakew --build !BUILD_ARGS! --target "%TARGET%"
    if errorlevel 1 (
        if not defined WRAP_QUIET echo [ERROR] CMake build failed for !BUILD_NAME! target "%TARGET%".
        exit /b 1
    )
    if not defined WRAP_QUIET echo Build completed successfully for !BUILD_NAME! target "%TARGET%".
)
exit /b 0

:: --- The environment of the build-base preset in CMakePresets.json; keep the two in step ---
:setToolchainEnvironment
set "SOURCE_DIR=%~dp0"
set "SOURCE_DIR=%SOURCE_DIR:~0,-1%"
set "VSINSTALLDIR=%SOURCE_DIR%\MSVC1400-SP1"
set "VCINSTALLDIR=%SOURCE_DIR%\MSVC1400-SP1\VC"
set "FrameworkDir=C:\WINDOWS\Microsoft.NET\Framework"
set "FrameworkVersion=v2.0.50727"
set "FrameworkSDKDir=%SOURCE_DIR%\MSVC1400-SP1\SDK\v2.0"
set "DevEnvDir=%SOURCE_DIR%\MSVC1400-SP1\Common7\IDE"
set "PATH=%SOURCE_DIR%\MSVC1400-SP1\Common7\IDE;%SOURCE_DIR%\MSVC1400-SP1\VC\bin;%SOURCE_DIR%\MSVC1400-SP1\Common7\Tools;%SOURCE_DIR%\MSVC1400-SP1\Common7\Tools\Bin;%SOURCE_DIR%\MSVC1400-SP1\VC\PlatformSDK\Bin;C:\WINDOWS\Microsoft.NET\Framework\v2.0.50727;%PATH%"
set "INCLUDE=%SOURCE_DIR%\MSVC1400-SP1\VC\include;%SOURCE_DIR%\MSVC1400-SP1\VC\PlatformSDK\Include"
set "LIB=%SOURCE_DIR%\MSVC1400-SP1\VC\lib;%SOURCE_DIR%\MSVC1400-SP1\VC\PlatformSDK\Lib"
set "LIBPATH=C:\WINDOWS\Microsoft.NET\Framework\v2.0.50727"
exit /b 0
