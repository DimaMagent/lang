@echo off
setlocal enabledelayedexpansion

set "EXE=build\cfg8.exe"
set "OUT_DIR=build\test_xml"
set "PASS=0"
set "FAIL=0"

if not exist "%OUT_DIR%" mkdir "%OUT_DIR%"

if not exist "%EXE%" (
    call run.bat configs\game_server.cfg build\test_out.xml >nul
    if errorlevel 1 (
        echo [FAIL] Build failed
        exit /b 1
    )
)

for %%F in (tests\valid_*.cfg) do (
    "%EXE%" -i "%%F" > "%OUT_DIR%\%%~nF.xml" 2>build\err.txt
    if !errorlevel! equ 0 (
        echo [PASS] %%F  ^(output: %OUT_DIR%\%%~nF.xml^)
        set /a PASS+=1
    ) else (
        echo [FAIL] %%F
        type build\err.txt
        del /q "%OUT_DIR%\%%~nF.xml" 2>nul
        set /a FAIL+=1
    )
)

for %%F in (tests\invalid_*.cfg) do (
    "%EXE%" -i "%%F" >nul 2>build\err.txt
    if !errorlevel! neq 0 (
        echo [PASS] %%F ^(rejected as expected^)
        set /a PASS+=1
    ) else (
        echo [FAIL] %%F ^(expected error^)
        set /a FAIL+=1
    )
)

echo Summary: PASS=%PASS%, FAIL=%FAIL%
if %FAIL% neq 0 exit /b 1
endlocal
