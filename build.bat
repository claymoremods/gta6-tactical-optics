@echo off
setlocal
cd /d "%~dp0"
if not defined MENU set "MENU=C:\Users\clare\Desktop\Game Dev\larp-tinkering\clothes\saltwind\menu\upstream\menu-src"
set "VS=C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
call "%VS%" >nul || exit /b 1
if not exist build mkdir build
lib /nologo /machine:x64 /def:"%MENU%\sdk\vicehook\ViceHook.def" /out:build\ViceHook.lib >nul || exit /b 1
cl /nologo /std:c++17 /O2 /EHsc /MT /LD /utf-8 /W3 /Brepro /D_CRT_SECURE_NO_WARNINGS /I"%MENU%\include" /I"%MENU%\sdk\vicehook\inc" src\tactical_optics.cpp /Fo:build\ /Fe:build\TacticalOptics.asi /link /NOLOGO /Brepro /LIBPATH:build ViceHook.lib user32.lib || exit /b 1
echo Built TacticalOptics.asi
