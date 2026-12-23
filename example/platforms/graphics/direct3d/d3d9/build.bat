@echo off

rem This will use VS2015 for compiler
call "C:\Program Files (x86)\Microsoft Visual Studio 14.0\VC\vcvarsall.bat" x86

if not exist bin mkdir bin
cl /D_CRT_SECURE_NO_DEPRECATE /nologo /W3 /fp:fast /Gm- /Febin\demo.exe /Fobin\ main.c user32.lib d3d9.lib /link /incremental:no
