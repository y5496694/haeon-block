@echo off
setlocal
if "%~1"=="" goto play
if /i "%~1"=="play" goto play
call "%~dp0legacy\haeon.cmd" %*
exit /b %errorlevel%
:play
call "%~dp0play.cmd"
