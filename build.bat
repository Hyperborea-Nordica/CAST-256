@echo off
REM Build script for CAST-256 CLI utility
REM Автоматически определяет доступный компилятор

echo.
echo ================================================================
echo   CAST-256 Build Script
echo ================================================================
echo.

REM Check for MinGW
where gcc >nul 2>nul
if %ERRORLEVEL% EQU 0 (
    echo Found: GCC (MinGW)
    echo Building with MinGW...
    echo.
    mingw32-make
    goto :done
)

REM Check for MSVC
where cl >nul 2>nul
if %ERRORLEVEL% EQU 0 (
    echo Found: MSVC
    echo Building with MSVC...
    echo.
    nmake -f Makefile.msvc
    goto :done
)

REM No compiler found
echo ERROR: No compiler found!
echo.
echo Please install one of the following:
echo   - MinGW-w64: https://www.mingw-w64.org/
echo   - Visual Studio: https://visualstudio.microsoft.com/
echo.
goto :end

:done
if %ERRORLEVEL% EQU 0 (
    echo.
    echo ================================================================
    echo   Build completed successfully!
    echo   Executable: cast256.exe
    echo ================================================================
    echo.
    echo Try: cast256.exe --help
    echo.
) else (
    echo.
    echo ================================================================
    echo   Build failed!
    echo ================================================================
    echo.
)

:end

