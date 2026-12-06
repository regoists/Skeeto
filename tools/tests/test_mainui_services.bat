@echo off
python "%~dp0run_native_fixture.py" mainui_services
exit /b %errorlevel%
