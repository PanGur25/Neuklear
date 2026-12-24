@echo off

rem This will use VS2015 for compiler
call "C:\Program Files (x86)\Microsoft Visual Studio 14.0\VC\vcvarsall.bat" x86

fxc.exe /nologo /T vs_4_0_level_9_0 /E vs /Zpc /Ges /Fh ..\..\..\..\..\src\system\windows\d3d11\neuklear_d3d11_vertex_shader.h /Vn nk_d3d11_vertex_shader /Qstrip_reflect /Qstrip_debug /Qstrip_priv ..\..\..\..\..\src\system\windows\d3d11\neuklear_d3d11.hlsl
fxc.exe /nologo /T ps_4_0_level_9_0 /E ps /Zpc /Ges /Fh ..\..\..\..\..\src\system\windows\d3d11\neuklear_d3d11_pixel_shader.h /Vn nk_d3d11_pixel_shader /Qstrip_reflect /Qstrip_debug /Qstrip_priv ..\..\..\..\..\src\system\windows\d3d11\neuklear_d3d11.hlsl

if not exist bin mkdir bin
cl /D_CRT_SECURE_NO_DEPRECATE /nologo /W3 /fp:fast /Gm- /Febin\demo.exe /Fobin\ main.c user32.lib dxguid.lib d3d11.lib /link /incremental:no
