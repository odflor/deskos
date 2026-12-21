@echo off
setlocal

rem Arrancar DESK-OS con el lanzador normal.
call "%~dp0run-vice.cmd" %*
exit /b %errorlevel%
