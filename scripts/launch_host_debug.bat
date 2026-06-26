@echo off
setlocal

set BUILD_DIR=%~dp0..\cmake-build-debug-visual-studio
set FILTERGRAPH=%~dp0..\LoadAddictive.filtergraph
set PLUGIN_HOST=C:\Users\Projektor\JUCE\extras\AudioPluginHost\Builds\VisualStudio2022\x64\Debug\App\AudioPluginHost.exe

echo [1/2] Building Addictive_VST3 (Debug)...
cmake --build "%BUILD_DIR%" --target Addictive_VST3 --config Debug
if errorlevel 1 (
    echo BUILD FAILED
    exit /b 1
)

echo [2/2] Launching AudioPluginHost...
start "" "%PLUGIN_HOST%" "%FILTERGRAPH%"
