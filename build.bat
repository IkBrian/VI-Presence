@echo off
rem Builds VI-Presence.dll. Set VODKA_DIR to your VODKA folder to also install it into VODKA_DIR\mods.
rem   example:  set VODKA_DIR=C:\Games\VODKA  then  build.bat
setlocal
cd /d "%~dp0"
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
for /f "usebackq delims=" %%i in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VS=%%i"
if not defined VS (echo Visual Studio C++ build tools not found & exit /b 1)
call "%VS%\VC\Auxiliary\Build\vcvars64.bat" >nul 2>&1 || exit /b 1
if not exist third_party\imgui\imgui.cpp (echo Dear ImGui is missing: run "git submodule update --init". & exit /b 1)
if not exist obj mkdir obj
set IMGUI=third_party\imgui
rem Direct3D is delay-loaded: under Wine the window uses OpenGL, and d3d11.dll is never loaded
rem /MT links the C++ runtime in, so the DLL works on PCs without the VC++ redistributable
set FLAGS=/nologo /O2 /MT /EHsc /std:c++20 /utf-8 /DNOMINMAX /Foobj\ /I%IMGUI% /I%IMGUI%\backends
set IMGUI_SRC=%IMGUI%\imgui.cpp %IMGUI%\imgui_draw.cpp %IMGUI%\imgui_tables.cpp %IMGUI%\imgui_widgets.cpp %IMGUI%\backends\imgui_impl_win32.cpp %IMGUI%\backends\imgui_impl_dx11.cpp %IMGUI%\backends\imgui_impl_opengl2.cpp
if not exist obj\imgui_impl_opengl2.obj (cl %FLAGS% /c %IMGUI_SRC% || exit /b 1)
cl %FLAGS% /c VI-Presence.cpp menu.cpp || exit /b 1
rc /nologo /fo obj\VI-Presence.res VI-Presence.rc || exit /b 1
link /nologo /DLL /OUT:VI-Presence.dll obj\*.obj obj\VI-Presence.res kernel32.lib user32.lib gdi32.lib shell32.lib d3d11.lib dxgi.lib dwmapi.lib d3dcompiler.lib urlmon.lib ole32.lib windowscodecs.lib opengl32.lib ws2_32.lib delayimp.lib /DELAYLOAD:d3d11.dll /DELAYLOAD:d3dcompiler_47.dll || exit /b 1
del VI-Presence.exp VI-Presence.lib 2>nul
if defined VODKA_DIR copy /y VI-Presence.dll "%VODKA_DIR%\mods\" >nul && echo Installed to %VODKA_DIR%\mods
