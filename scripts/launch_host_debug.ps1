$BuildDir    = Resolve-Path "$PSScriptRoot\..\cmake-build-debug-visual-studio"
$Filtergraph = Resolve-Path "$PSScriptRoot\..\LoadAddictive.filtergraph"
$PluginHost  = "C:\Users\Projektor\JUCE\extras\AudioPluginHost\Builds\VisualStudio2022\x64\Debug\App\AudioPluginHost.exe"

$cmakeCmd = Get-Command cmake -ErrorAction SilentlyContinue
if ($cmakeCmd) {
    $CMake = $cmakeCmd.Source
} else {
    $clionCmake = Get-ChildItem "C:\Program Files\JetBrains" -Recurse -Filter "cmake.exe" -ErrorAction SilentlyContinue |
        Where-Object { $_.FullName -match "\\cmake\\win\\x64\\bin\\" } |
        Select-Object -First 1
    if ($clionCmake) {
        $CMake = $clionCmake.FullName
        Write-Host "Using CMake from CLion: $CMake"
    } else {
        Write-Error "cmake not found. Add cmake to your PATH or install it from https://cmake.org/download/"
        exit 1
    }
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
