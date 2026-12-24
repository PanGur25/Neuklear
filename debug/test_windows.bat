@echo off
rem Builds and runs the tests on Windows, as "make test" does on Linux. Run it from the
rem "x64 Native Tools Command Prompt" of Visual Studio. Names of tests as arguments run
rem only those, for example: debug\test_windows.bat test_text test_gdi
setlocal enabledelayedexpansion
cd /d "%~dp0.."
if not exist debug\bin mkdir debug\bin
set "names=%*"
if not defined names set "names=test_values test_memory test_text test_undo test_popup test_layout test_input test_keys test_focus test_focus_random test_software test_fonts test_dock test_style test_sheet test_modules test_editors test_font test_font_cyrillic test_pad test_gdi test_gdi_multi test_gdip test_window_keys test_window_size test_window_owned test_window_dock"
set "libs=user32.lib gdi32.lib msimg32.lib gdiplus.lib shlwapi.lib"
set failed=
for %%t in (%names%) do call :one %%t
if defined failed (
    echo FAILED:%failed%
    exit /b 1
)
echo all passed
exit /b 0

:one
set source=%1
set switch=
if %1==test_font_cyrillic set "source=test_font" & set "switch=/DNK_INCLUDE_CYRILLIC"
if %1==test_gdi_multi set "source=test_gdi" & set "switch=/DNK_TEST_GDI_MULTI"
echo == %1
cl /nologo /W3 /wd4996 /wd4244 /Zi /O1 /utf-8 /fsanitize=address %switch% debug\%source%.c /Fodebug\bin\%1.obj /Fddebug\bin\%1.pdb /Fe:debug\bin\%1.exe %libs% >debug\bin\%1.txt
if errorlevel 1 (
    type debug\bin\%1.txt
    set "failed=!failed! %1"
    exit /b
)
debug\bin\%1.exe
if errorlevel 1 set "failed=!failed! %1"
exit /b
