@echo off
rem Lance Bank Composer avec le Python de MSYS2 (le "python" de Windows n est qu un raccourci Store).
start "" "C:\msys64\mingw64\bin\pythonw.exe" "%~dp0bank_composer.py" %*
