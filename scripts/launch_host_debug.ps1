$BuildDir    = Resolve-Path "$PSScriptRoot\..\cmake-build-debug-visual-studio"
$Filtergraph = Resolve-Path "$PSScriptRoot\..\LoadAddictive.filtergraph"
$PluginHost  = "C:\Users\Projektor\JUCE\extras\AudioPluginHost\Builds\VisualStudio2022\x64\Debug\App\AudioPluginHost.exe"
$CMake       = "C:\Program Files\JetBrains\CLion 2026.1.3\bin\cmake\win\x64\bin\cmake.exe"

Write-Host "[1/2] Building Addictive_VST3 (Debug)..."
& $CMake --build $BuildDir --target Addictive_VST3 --config Debug
if ($LASTEXITCODE -ne 0) { Write-Error "Build failed"; exit 1 }

Write-Host "[2/2] Launching AudioPluginHost..."
& $PluginHost $Filtergraph
