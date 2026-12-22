@echo off
setlocal
set "QSG_RHI_DISABLE_DISK_CACHE=1"
set "QT_DISABLE_SHADER_DISK_CACHE=1"
start "" "%~dp0bin\mixo.exe" --user-data-dir "%~dp0Data" %*
