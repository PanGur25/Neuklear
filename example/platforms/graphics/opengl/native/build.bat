@echo off
rem Run it from the "x64 Native Tools Command Prompt" of Visual Studio.
if not exist bin mkdir bin
cl /nologo /W3 /O2 /utf-8 /Febin\demo.exe /Fobin\ main.c /link /incremental:no
