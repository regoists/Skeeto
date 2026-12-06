@echo off
python "%~dp0run_native_fixture.py" nav_budget
exit /b %errorlevel%
