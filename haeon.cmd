@echo off
setlocal
set "EMSDK_QUIET=1"
if /i "%~1"=="rebuild" if exist "%~dp0.haeon\toolchain\env.cmd" call "%~dp0.haeon\toolchain\env.cmd"
if /i "%~1"=="rebuild-web" if exist "%~dp0.haeon\emsdk\emsdk_env.bat" call "%~dp0.haeon\emsdk\emsdk_env.bat" >nul
set "PYTHONUTF8=1"
python -B "%~dp0cli\haeon.py" %*
exit /b %errorlevel%
