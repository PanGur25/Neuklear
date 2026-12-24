@echo off
rem Builds and runs the tests on Windows, as "make test" does on Linux. Run it from the
rem "x64 Native Tools Command Prompt" of Visual Studio. Names of tests as arguments run
rem only those, for example: debug\test_windows.bat test_text test_gdi
setlocal enabledelayedexpansion
cd /d "%~dp0.."
set bin=debug\bin
rem NEUKLEAR_OPENGL is a folder with another opengl32.dll, for example that of Mesa. The
rem programs of such a run get a folder of their own, no other program sees these files.
if defined NEUKLEAR_OPENGL set bin=debug\bin\opengl
if not exist %bin% mkdir %bin%
if defined NEUKLEAR_OPENGL (
    copy /y "%NEUKLEAR_OPENGL%\*.dll" %bin% >nul || exit /b 1
)
set "names=%*"
if not defined names set "names=test_values test_memory test_text test_undo test_popup test_layout test_input test_keys test_focus test_focus_random test_software test_fonts test_dock test_style test_sheet test_modules test_editors test_font test_font_cyrillic test_pad test_gdi test_gdi_multi test_gdip test_opengl_probe test_graphics_gl test_window_keys test_window_size test_window_owned test_window_dock"
set "libs=user32.lib gdi32.lib msimg32.lib gdiplus.lib shlwapi.lib"
set failed=
set skipped=
for %%t in (%names%) do call :one %%t
if defined skipped (
    echo skipped in part:%skipped%
    for %%t in (%skipped%) do findstr /b /c:"SKIPPED" %bin%\%%t.log
)
if defined failed (
    echo FAILED:%failed%
    exit /b 1
)
if defined skipped (echo passed, but not all was tested, see above) else echo all passed
exit /b 0

:one
set source=%1
set switch=
if %1==test_font_cyrillic set "source=test_font" & set "switch=/DNK_INCLUDE_CYRILLIC"
if %1==test_gdi_multi set "source=test_gdi" & set "switch=/DNK_TEST_GDI_MULTI"
if %1==test_graphics_gl set "source=graphics\test_graphics" & set "switch=/DNK_TEST_ONLY_OPENGL"
set pictures=
if %1==test_graphics_gl if defined GITHUB_ACTIONS set pictures=%bin%\picture
echo == %1
cl /nologo /W3 /wd4996 /wd4244 /Zi /O1 /utf-8 /fsanitize=address %switch% debug\%source%.c /Fo%bin%\%1.obj /Fd%bin%\%1.pdb /Fe:%bin%\%1.exe %libs% >%bin%\%1.txt
if errorlevel 1 (
    type %bin%\%1.txt
    set "failed=!failed! %1"
    if defined GITHUB_ACTIONS echo ::error title=%1::does not compile
    exit /b
)
%bin%\%1.exe %pictures% >%bin%\%1.log 2>&1
set code=!errorlevel!
type %bin%\%1.log
if not !code!==0 set "failed=!failed! %1"
findstr /b /c:"SKIPPED" %bin%\%1.log >nul && set "skipped=!skipped! %1"
rem GitHub shows these lines beside the result
if defined GITHUB_ACTIONS (
    if not !code!==0 echo ::error title=%1::failed with code !code!
    for /f "delims=" %%l in ('findstr /b /c:"SKIPPED" /c:"  FAILED" /c:"no window" /c:"it is not clear" /c:"OpenGL of" %bin%\%1.log') do echo ::notice title=%1::%%l
)
exit /b
