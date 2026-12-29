@echo off
cd /d "%~dp0"
call "C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul 2>nul
cl /nologo /std:c++17 /EHsc /O2 main.cpp window.cpp draw.cpp /Fe:game.exe /link user32.lib gdi32.lib opengl32.lib
if errorlevel 1 (
    pause
    exit /b 1
)
del *.obj
start game.exe
