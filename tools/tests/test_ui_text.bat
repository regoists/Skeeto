@echo off
python "%~dp0run_native_fixture.py" ui_text
exit /b %errorlevel%
