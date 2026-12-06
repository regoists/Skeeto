@echo off
python "%~dp0run_native_fixture.py" memread
exit /b %errorlevel%
