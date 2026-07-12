@echo off
set "PROJECT_DIR=%~dp0STM32CubeIDE"
set "WORKSPACE_DIR=%~dp0.."
start "" "C:\Users\Public\Desktop\STM32CubeIDE 1.19.0.lnk" -data "%WORKSPACE_DIR%" -import "%PROJECT_DIR%"
