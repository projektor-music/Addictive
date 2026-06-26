$BuildDir    = Resolve-Path "$PSScriptRoot\..\cmake-build-debug-visual-studio"
$Filtergraph = Resolve-Path "$PSScriptRoot\..\LoadAddictive.filtergraph"
$PluginHost  = "$PSScriptRoot\..\lib\JUCE\extras\AudioPluginHost\Builds\VisualStudio2022\x64\Debug\App\AudioPluginHost.exe"

$cmakeCmd = Get-Command cmake -ErrorAction SilentlyContinue
if ($cmakeCmd) {
    $CMake = $cmakeCmd.Source
} else {
    Write-Error "cmake not found on PATH. Install cmake globally (winget install Kitware.CMake) or add your IDE's cmake bin folder to your PATH."
    exit 1
}

if (-not (Test-Path $PluginHost)) {
    Write-Error "AudioPluginHost not found at:`n  $PluginHost`nBuild it from lib/JUCE/extras/AudioPluginHost in Visual Studio 2022 (Debug x64) first."
    exit 1
}

$running = Get-Process -Name "AudioPluginHost" -ErrorAction SilentlyContinue
if ($running) {
    Write-Host "Closing AudioPluginHost (VST3 file is locked while it runs)..."
    $running | Stop-Process -Force
    Start-Sleep -Milliseconds 500
}

Write-Host "[1/2] Building Addictive_VST3 (Debug)..."
& $CMake --build $BuildDir --target Addictive_VST3 --config Debug
if ($LASTEXITCODE -ne 0) { Write-Error "Build failed"; exit 1 }

Write-Host "[2/2] Launching AudioPluginHost..."
& $PluginHost $Filtergraph
