@echo off
:: 在最开始就设置错误处理，确保能看到错误信息
setlocal enabledelayedexpansion

:: 设置代码页
chcp 65001 >nul 2>&1
if %errorlevel% neq 0 (
    echo Warning: Failed to set UTF-8 code page
)

echo ========================================
echo Build Script Started
echo Current Directory: %CD%
echo Script Location: %~dp0
echo ========================================
echo.

:: Auto detect Qt installation path
echo [Step 1] Detecting Qt installation path...
set "QT_PATH="
set "MINGW_PATH="

:: Check common Qt installation paths
set FOUND_QT=0
for %%d in (C D E F) do (
    if !FOUND_QT! equ 0 (
        echo Checking drive %%d: for Qt...
        
        :: 检测 Qt 6.10.x 版本
        if exist "%%d:\Qt\6.10.1\mingw_64\bin\qmake.exe" (
            set "QT_PATH=%%d:\Qt\6.10.1\mingw_64"
            set FOUND_QT=1
            goto :found_qt
        )
        if exist "%%d:\Qt\6.10.0\mingw_64\bin\qmake.exe" (
            set "QT_PATH=%%d:\Qt\6.10.0\mingw_64"
            set FOUND_QT=1
            goto :found_qt
        )
        
        :: 检测 Qt 6.9.x 版本
        if exist "%%d:\Qt\6.9.1\mingw_64\bin\qmake.exe" (
            set "QT_PATH=%%d:\Qt\6.9.1\mingw_64"
            set FOUND_QT=1
            goto :found_qt
        )
        if exist "%%d:\Qt\6.9.0\mingw_64\bin\qmake.exe" (
            set "QT_PATH=%%d:\Qt\6.9.0\mingw_64"
            set FOUND_QT=1
            goto :found_qt
        )
        
        :: 检测 Qt 6.8.x 版本
        if exist "%%d:\Qt\6.8.2\mingw_64\bin\qmake.exe" (
            set "QT_PATH=%%d:\Qt\6.8.2\mingw_64"
            set FOUND_QT=1
            goto :found_qt
        )
        if exist "%%d:\Qt\6.8.1\mingw_64\bin\qmake.exe" (
            set "QT_PATH=%%d:\Qt\6.8.1\mingw_64"
            set FOUND_QT=1
            goto :found_qt
        )
        if exist "%%d:\Qt\6.8.0\mingw_64\bin\qmake.exe" (
            set "QT_PATH=%%d:\Qt\6.8.0\mingw_64"
            set FOUND_QT=1
            goto :found_qt
        )
        
        :: 检测 Qt 6.7.x 版本
        if exist "%%d:\Qt\6.7.0\mingw_64\bin\qmake.exe" (
            set "QT_PATH=%%d:\Qt\6.7.0\mingw_64"
            set FOUND_QT=1
            goto :found_qt
        )
        
        :: 检测 Qt 6.6.x 版本
        if exist "%%d:\Qt\6.6.0\mingw_64\bin\qmake.exe" (
            set "QT_PATH=%%d:\Qt\6.6.0\mingw_64"
            set FOUND_QT=1
            goto :found_qt
        )
    )
)

:: If auto detection fails, prompt user to set manually
:not_found
echo.
echo ========================================
echo ERROR: Qt installation path not found
echo ========================================
echo.
echo Searched for Qt versions: 6.10.1, 6.10.0, 6.9.1, 6.9.0, 6.8.2, 6.8.1, 6.8.0, 6.7.0, 6.6.0
echo.
echo Please check:
echo 1. Is Qt installed at C:\Qt\6.10.1\mingw_64 ?
echo 2. Or edit this file and set QT_PATH manually
echo.
echo Example:
echo   set QT_PATH=C:\Qt\6.10.1\mingw_64
echo.
pause
exit /b 1

:found_qt
echo.
echo ========================================
echo Qt Found!
echo QT_PATH: %QT_PATH%
echo ========================================
echo.

:: Detect Mingw path
echo [Step 2] Detecting MinGW path...
set FOUND_MINGW=0

if exist "%QT_PATH%\..\Tools\mingw1310_64\bin\gcc.exe" (
    set "MINGW_PATH=%QT_PATH%\..\Tools\mingw1310_64"
    set FOUND_MINGW=1
    goto :found_mingw
)

if exist "%QT_PATH%\..\Tools\mingw1120_64\bin\gcc.exe" (
    set "MINGW_PATH=%QT_PATH%\..\Tools\mingw1120_64"
    set FOUND_MINGW=1
    goto :found_mingw
)

if exist "%QT_PATH%\..\Tools\mingw810_64\bin\gcc.exe" (
    set "MINGW_PATH=%QT_PATH%\..\Tools\mingw810_64"
    set FOUND_MINGW=1
    goto :found_mingw
)

:: 尝试动态搜索 MinGW 目录
if %FOUND_MINGW% equ 0 (
    echo Searching for MinGW in Qt Tools directory...
    for /f "delims=" %%a in ('dir /b /ad "%QT_PATH%\..\Tools\" 2^>nul') do (
        echo Checking: %%a
        if exist "%QT_PATH%\..\Tools\%%a\bin\gcc.exe" (
            set "MINGW_PATH=%QT_PATH%\..\Tools\%%a"
            set FOUND_MINGW=1
            goto :found_mingw
        )
    )
)

if %FOUND_MINGW% equ 0 (
    echo Warning: MinGW not found in Qt Tools, using Qt path as fallback
    set "MINGW_PATH=%QT_PATH%"
)

:found_mingw
echo MINGW_PATH: %MINGW_PATH%
echo.

:: Auto detect CMake path
echo [Step 3] Detecting CMake installation path...
set "CMAKE_EXE="
set FOUND_CMAKE=0

:: 检测 Qt Tools 目录下的 CMake
if exist "%QT_PATH%\..\Tools\CMake_64\bin\cmake.exe" (
    set "CMAKE_EXE=%QT_PATH%\..\Tools\CMake_64\bin\cmake.exe"
    set FOUND_CMAKE=1
    echo Found CMake in Qt Tools (CMake_64)
    goto :found_cmake
)

if exist "%QT_PATH%\..\Tools\CMake\bin\cmake.exe" (
    set "CMAKE_EXE=%QT_PATH%\..\Tools\CMake\bin\cmake.exe"
    set FOUND_CMAKE=1
    echo Found CMake in Qt Tools (CMake)
    goto :found_cmake
)

:: 检测 Program Files 目录
if exist "C:\Program Files\CMake\bin\cmake.exe" (
    set "CMAKE_EXE=C:\Program Files\CMake\bin\cmake.exe"
    set FOUND_CMAKE=1
    echo Found CMake in Program Files
    goto :found_cmake
)

if exist "C:\Program Files (x86)\CMake\bin\cmake.exe" (
    set "CMAKE_EXE=C:\Program Files (x86)\CMake\bin\cmake.exe"
    set FOUND_CMAKE=1
    echo Found CMake in Program Files (x86)
    goto :found_cmake
)

:: 尝试从 PATH 中查找 cmake
echo Checking PATH for cmake...
for %%X in (cmake.exe) do (
    set "CMAKE_CHECK=%%~$PATH:X"
    if not "!CMAKE_CHECK!"=="" (
        set "CMAKE_EXE=!CMAKE_CHECK!"
        set FOUND_CMAKE=1
        echo Found CMake in PATH: !CMAKE_EXE!
        goto :found_cmake
    )
)

if %FOUND_CMAKE% equ 0 (
    echo.
    echo ========================================
    echo ERROR: CMake not found!
    echo ========================================
    echo.
    echo Please install CMake or add it to PATH
    echo.
    pause
    exit /b 1
)

:found_cmake
echo CMAKE_EXE: %CMAKE_EXE%
echo.

:: Set environment variables
echo [Step 4] Setting up environment...
set "PATH=%MINGW_PATH%\bin;%QT_PATH%\bin;%PATH%"
echo PATH updated
echo.

:: Set build directory
set "BUILD_DIR=build"
set "SOURCE_DIR=%~dp0"

echo [Step 5] Preparing build directory...
:: Clean build directory
if exist "%BUILD_DIR%" (
    echo Cleaning existing build directory...
    rmdir /s /q "%BUILD_DIR%" 2>nul
    if %errorlevel% neq 0 (
        echo Warning: Failed to clean build directory completely
    )
)

:: Create build directory
echo Creating build directory...
mkdir "%BUILD_DIR%" 2>nul
if %errorlevel% neq 0 (
    echo ERROR: Failed to create build directory
    pause
    exit /b 1)

cd "%BUILD_DIR%"
if %errorlevel% neq 0 (
    echo ERROR: Failed to enter build directory
    pause
    exit /b 1
)

echo Current directory: %CD%
echo.

:: Show build information
echo ========================================
echo Build Configuration
echo ========================================
echo Qt Path:      %QT_PATH%
echo MinGW Path:   %MINGW_PATH%
echo CMake:        %CMAKE_EXE%
echo Build Dir:    %CD%
echo Source Dir:   %SOURCE_DIR%
echo ========================================
echo.

:: Configure CMake
echo [Step 6] Configuring with CMake...
echo This may take a few minutes...
echo.

"%CMAKE_EXE%" ^
    -G "MinGW Makefiles" ^
    -DCMAKE_PREFIX_PATH="%QT_PATH%" ^
    -DCMAKE_C_COMPILER="%MINGW_PATH%\bin\gcc.exe" ^
    -DCMAKE_CXX_COMPILER="%MINGW_PATH%\bin\g++.exe" ^
    -DCMAKE_BUILD_TYPE=Release ^
    -DHG_PROJECT_ROOT_FS="%SOURCE_DIR%" ^
    -DPLATFORM="win32" ^
    "%SOURCE_DIR%" > build_log.txt 2>&1

if %errorlevel% neq 0 (
    echo.
    echo ========================================
    echo ERROR: CMake configuration failed!
    echo ========================================
    echo.
    echo Error log:
    type build_log.txt
    echo.
    pause
    exit /b %errorlevel%
)

echo CMake configuration successful!
echo.

:: Build project
echo [Step 7] Building project...
echo This may take several minutes...
echo.

"%MINGW_PATH%\bin\mingw32-make.exe" -j4 >> build_log.txt 2>&1

if %errorlevel% neq 0 (
    echo.
    echo ========================================
    echo ERROR: Build failed!
    echo ========================================
    echo.
    echo Last 30 lines of build log:
    powershell -Command "Get-Content build_log.txt | Select-Object -Last 30"
    echo.
    echo Full log available at: %CD%\build_log.txt
    echo.
    pause
    exit /b %errorlevel%
)

:: Show build result
echo.
echo ========================================
echo Build completed successfully!
echo ========================================
echo.

:: Show generated executable files
echo Generated files:
dir *.exe /b 2>nul
if %errorlevel% neq 0 (
    echo (No .exe files in build root, checking subdirectories...)
    dir /s /b *.exe 2>nul | findstr /v "build_log.txt"
)

echo.
echo Build directory: %CD%
echo Build log: %CD%\build_log.txt
echo.

pause
endlocal
