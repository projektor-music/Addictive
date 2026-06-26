$ProjectDir = (Resolve-Path "$PSScriptRoot\..").Path
$BuildDir   = "$ProjectDir\VST3 Release"
$CMake      = "C:\Program Files\JetBrains\CLion 2026.1.3\bin\cmake\win\x64\bin\cmake.exe"

if (-not (Test-Path $BuildDir)) {
    Write-Host "[1/2] Configuring Release build (first time)..."
    & $CMake -G "Visual Studio 17 2022" -S $ProjectDir -B $BuildDir
    if ($LASTEXITCODE -ne 0) { Write-Error "Configure failed"; exit 1 }
    Write-Host "[2/2] Building Addictive_VST3 (Release)..."
} else {
    Write-Host "[1/1] Building Addictive_VST3 (Release)..."
}

& $CMake --build $BuildDir --target Addictive_VST3 --config Release
if ($LASTEXITCODE -ne 0) { Write-Error "Build failed"; exit 1 }

$VstPath = "$BuildDir\Addictive_artefacts\Release\VST3\Addictive.vst3"
Write-Host ""
Write-Host "Done: $VstPath"
