@echo off
rem Run it from the "x64 Native Tools Command Prompt" of Visual Studio.
if not exist bin\fonts mkdir bin\fonts
if not exist bin\styles mkdir bin\styles
rem Only what the program reads: the fonts of its text editor and the styles.
rem It writes classic.nks itself, a changed one must not get lost.
copy /Y "..\..\..\..\resource\CC0_fonts\Dzvin Sans\*.ttf" bin\fonts >nul || exit /b 1
copy /Y ..\..\..\..\resource\CC0_fonts\Found\*.ttf bin\fonts >nul || exit /b 1
copy /Y ..\..\..\..\resource\styles\renaissance.nks bin\styles >nul || exit /b 1
cl /nologo /W3 /O2 /utf-8 /Febin\demo.exe /Fobin\ main.c /link /incremental:no
