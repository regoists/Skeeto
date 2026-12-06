@echo off
python "%~dp0run_native_fixture.py" minimap_disc
exit /b %errorlevel%
