@echo off
python "%~dp0run_native_fixture.py" supply_radar_settings
exit /b %errorlevel%
