@echo off
REM Demo script for CAST-256 utility

echo.
echo ════════════════════════════════════════════════════════════════
echo   CAST-256 Encryption Demo
echo ════════════════════════════════════════════════════════════════
echo.

REM Check if executable exists
if not exist cast256.exe (
    echo ERROR: cast256.exe not found!
    echo Please run build.bat first.
    echo.
    pause
    exit /b 1
)

REM Create test file
echo Creating test file...
echo This is a secret message! > test_input.txt
echo Это секретное сообщение на русском языке. >> test_input.txt
echo Testing CAST-256 encryption from Bruce Schneier's book. >> test_input.txt
echo ════════════════════════════════════════════════════════════════ >> test_input.txt
echo.

REM Show original file
echo Original file content:
echo ----------------------------------------------------------------
type test_input.txt
echo ----------------------------------------------------------------
echo.
pause

REM Encrypt with password
echo.
echo ════════════════════════════════════════════════════════════════
echo   Step 1: Encrypting with password
echo ════════════════════════════════════════════════════════════════
echo.
cast256.exe -e -i test_input.txt -o test_encrypted.bin -p MySecretPassword123 -m cbc
echo.
pause

REM Show encrypted file (hex dump of first 64 bytes)
echo.
echo Encrypted file (first 64 bytes in hex):
echo ----------------------------------------------------------------
powershell -Command "Format-Hex test_encrypted.bin -Count 64"
echo ----------------------------------------------------------------
echo.
pause

REM Decrypt
echo.
echo ════════════════════════════════════════════════════════════════
echo   Step 2: Decrypting
echo ════════════════════════════════════════════════════════════════
echo.
cast256.exe -d -i test_encrypted.bin -o test_output.txt -p MySecretPassword123
echo.
pause

REM Show decrypted file
echo.
echo Decrypted file content:
echo ----------------------------------------------------------------
type test_output.txt
echo ----------------------------------------------------------------
echo.

REM Compare files
echo.
echo Comparing original and decrypted files...
fc /B test_input.txt test_output.txt
if %ERRORLEVEL% EQU 0 (
    echo.
    echo ════════════════════════════════════════════════════════════════
    echo   SUCCESS! Files are identical.
    echo ════════════════════════════════════════════════════════════════
) else (
    echo.
    echo ════════════════════════════════════════════════════════════════
    echo   ERROR! Files are different!
    echo ════════════════════════════════════════════════════════════════
)
echo.

REM Cleanup option
echo.
set /p cleanup="Delete test files? (Y/N): "
if /i "%cleanup%"=="Y" (
    del test_input.txt test_encrypted.bin test_output.txt 2>nul
    echo Test files deleted.
)

echo.
echo Demo complete!
echo.
pause

