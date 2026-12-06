@echo off
python "%~dp0run_native_fixture.py" supply_radar_algorithms
exit /b %errorlevel%
