@echo off
rem Run it from the "x64 Native Tools Command Prompt" of Visual Studio.
if not exist bin\fonts mkdir bin\fonts
copy /Y "..\..\resource\CC0_fonts\Dzvin Sans\DzvinSans-Regular.ttf" bin\fonts >nul || exit /b 1
copy /Y "..\..\resource\CC0_fonts\Found\bedstead.ttf" bin\fonts >nul || exit /b 1
for %%p in (file_browser editors extended canvas skinning several_fonts several_windows) do (
    cl /nologo /W3 /O2 /utf-8 /D_CRT_SECURE_NO_WARNINGS /Febin\%%p.exe /Fobin\ %%p.c /link /incremental:no || exit /b 1
)
