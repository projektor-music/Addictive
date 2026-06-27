#Requires -Version 5.1
<#
.SYNOPSIS
    Creates new source files with Projucer-style templates.

.EXAMPLE
    .\new_file.ps1
    .\new_file.ps1 -Name MySlider -Type component -Dest src/Graphics/Components
    .\new_file.ps1 -Name AudioMath -Type cpp      -Dest src/Core/Util
    .\new_file.ps1 -Name Constants -Type header   -Dest src/Core/Util
#>
param(
    [string]$Name = "",
    [ValidateSet('component', 'cpp', 'header')]
    [string]$Type = "",
    [string]$Dest = ""
)

$ProjectRoot = (Resolve-Path "$PSScriptRoot\..").Path

function Read-Input ($prompt) {
    Write-Host $prompt -NoNewline
    return [Console]::ReadLine().Trim()
}

# ── Interactive prompts for anything not passed as an argument ───────────────
if (-not $Name) { $Name = Read-Input "Class name: " }
if (-not $Type) {
    Write-Host ""
    Write-Host "  [1] JUCE Component  (paint/resized, JUCE_DECLARE_NON_COPYABLE)"
    Write-Host "  [2] C++ Class       (constructor/destructor pair)"
    Write-Host "  [3] Header only     (#pragma once, no .cpp)"
    Write-Host ""
    $choice = Read-Input "Type [1/2/3]: "
    $Type   = @{ '1' = 'component'; '2' = 'cpp'; '3' = 'header' }[$choice]
    if (-not $Type) { Write-Error "Invalid choice '$choice'"; exit 1 }
} else {
    Write-Host "Type: $Type"
}
if (-not $Dest) {
    Write-Host ""
    Write-Host "  [1] Existing directory"
    Write-Host "  [2] New directory (type path)"
    Write-Host ""
    $mode = Read-Input "Destination mode [1/2]: "

    if ($mode -eq '1') {
        $allDirs = Get-ChildItem -Path "$ProjectRoot\src" -Directory -Recurse |
                   Sort-Object FullName |
                   ForEach-Object { $_.FullName.Substring($ProjectRoot.Length + 1) -replace '\\','/' }

        Write-Host ""
        $i = 1
        foreach ($dir in $allDirs) {
            Write-Host ("  [{0,2}] {1}" -f $i, $dir)
            $i++
        }
        Write-Host ""
        $choice = Read-Input "Directory [1-$($allDirs.Count)]: "
        if ($choice -match '^\d+$') {
            $idx = [int]$choice - 1
            if ($idx -ge 0 -and $idx -lt $allDirs.Count) {
                $Dest = $allDirs[$idx]
            } else {
                Write-Error "Invalid choice '$choice'"; exit 1
            }
        } else {
            Write-Error "Expected a number, got '$choice'"; exit 1
        }
    } elseif ($mode -eq '2') {
        $Dest = Read-Input "New path (relative to project root, e.g. src/Graphics/Components): "
    } else {
        Write-Error "Invalid choice '$mode'"; exit 1
    }
}

# ── Resolve / create destination directory ───────────────────────────────────
$DestPath = Join-Path $ProjectRoot $Dest
if (-not (Test-Path $DestPath)) {
    New-Item -ItemType Directory -Force $DestPath | Out-Null
    Write-Host "Created directory: $DestPath"
}

# ── Timestamp and author (mirrors Projucer format) ───────────────────────────
$now       = Get-Date
$timestamp = "$($now.Day) $($now.ToString('MMM yyyy h:mm:ss'))$($now.ToString('tt').ToLower())"
$author    = (git -C $ProjectRoot config user.name 2>$null)
if (-not $author) { $author = "Projektor" }

# ── Template blocks ───────────────────────────────────────────────────────────
function HeaderBlock($filename) {
@"
/*
  ==============================================================================

    $filename
    Created: $timestamp
    Author:  $author

  ==============================================================================
*/
"@
}

$hFile = Join-Path $DestPath "$Name.h"
$cFile = Join-Path $DestPath "$Name.cpp"

switch ($Type) {

    'component' {
        $hContent = @"
$(HeaderBlock "$Name.h")

#pragma once

#include <JuceHeader.h>

//==============================================================================
/*
*/

class $Name  : public juce::Component
{
public:
    $Name();
    ~$Name() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR ($Name)
};
"@

        $cContent = @"
$(HeaderBlock "$Name.cpp")

#include <JuceHeader.h>
#include "$Name.h"

//==============================================================================

$Name::$Name()
{
}

$Name::~$Name()
{
}

void $Name::paint (juce::Graphics& g)
{
}

void $Name::resized()
{
}
"@
        Set-Content -Path $hFile -Value $hContent -Encoding utf8
        Set-Content -Path $cFile -Value $cContent -Encoding utf8
        Write-Host "Created: $hFile"
        Write-Host "Created: $cFile"
    }

    'cpp' {
        $hContent = @"
$(HeaderBlock "$Name.h")

#pragma once

//==============================================================================

class $Name
{
public:
    $Name();
    ~$Name();

private:
};
"@

        $cContent = @"
$(HeaderBlock "$Name.cpp")

#include "$Name.h"

//==============================================================================

$Name::$Name()
{
}

$Name::~$Name()
{
}
"@
        Set-Content -Path $hFile -Value $hContent -Encoding utf8
        Set-Content -Path $cFile -Value $cContent -Encoding utf8
        Write-Host "Created: $hFile"
        Write-Host "Created: $cFile"
    }

    'header' {
        $hContent = @"
$(HeaderBlock "$Name.h")

#pragma once
"@
        Set-Content -Path $hFile -Value $hContent -Encoding utf8
        Write-Host "Created: $hFile"
    }
}
