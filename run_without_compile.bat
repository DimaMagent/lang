@echo off
setlocal enabledelayedexpansion
chcp 65001 >nul

set "SRC_DIR=src"
set "BUILD_DIR=build"
set "CONFIG_FILE=configs\game_server.cfg"
set "OUT_FILE=build\output.xml"

if not "%~1"=="" set "CONFIG_FILE=%~1"
if not "%~2"=="" set "OUT_FILE=%~2"

"%BUILD_DIR%\cfg8.exe" -i "%CONFIG_FILE%" > "%OUT_FILE%"
if errorlevel 1 exit /b 1
type "%OUT_FILE%"
endlocal
