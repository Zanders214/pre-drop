<#
    Builds the Windows installer, ZandersPreDrop-Windows-x64-Setup.exe, from a
    Release build with Inno Setup (PreDrop.iss). CI builds and tests it on every
    pull request; the release workflow publishes it.

    Run from anywhere after `cmake --build build --config Release`:

        ./packaging/windows/build-installer.ps1 [-BuildDir build] [-OutputDir dist] [-BuildNumber 5]

    The installer's version is the one in CMakeLists.txt, with the release's
    build number after it when one is given (0.1.0.5), as the macOS one has.
    Inno Setup 6.3 or later must be installed; on a CI runner without it, it
    is installed with Chocolatey.
#>
param (
    [string] $BuildDir = 'build',
    [string] $OutputDir = 'dist',
    [int] $BuildNumber = 0
)

$ErrorActionPreference = 'Stop'
$root = Resolve-Path (Join-Path $PSScriptRoot '..\..')

$cmake = Get-Content (Join-Path $root 'CMakeLists.txt') -Raw
if ($cmake -notmatch 'project\(PreDrop VERSION ([0-9.]+)') { throw 'No version in CMakeLists.txt' }
$Version = $Matches[1]
if ($BuildNumber -gt 0) { $Version = "$Version.$BuildNumber" }

# What the Release build made. Only its folder is looked in: the Visual
# Studio generator gives every configuration (Debug first) an AAX bundle
# holding only its desktop.ini. Each bundle holds a file of its own name, so
# only folders are looked for, and each must have that file.
$artefacts = Join-Path (Resolve-Path $BuildDir) 'PreDrop_artefacts\Release'
$vst3 = Get-ChildItem $artefacts -Recurse -Directory -Filter 'ZandersPreDrop.vst3' | Select-Object -First 1
$aax  = Get-ChildItem $artefacts -Recurse -Directory -Filter 'ZandersPreDrop.aaxplugin' | Select-Object -First 1
$exe  = Get-ChildItem $artefacts -Recurse -File -Filter 'ZandersPreDrop.exe' |
    Where-Object { $_.FullName -match '[\\/]Standalone[\\/]' } | Select-Object -First 1
if (-not $vst3) { throw "No ZandersPreDrop.vst3 under $artefacts" }
if (-not $aax)  { throw "No ZandersPreDrop.aaxplugin under $artefacts" }
if (-not $exe)  { throw "No standalone ZandersPreDrop.exe under $artefacts" }
foreach ($binary in @(
        (Join-Path $vst3.FullName 'Contents\x86_64-win\ZandersPreDrop.vst3'),
        (Join-Path $aax.FullName 'Contents\x64\ZandersPreDrop.aaxplugin'))) {
    if (-not (Test-Path $binary -PathType Leaf)) { throw "The bundle has no binary: $binary" }
}

function Find-Iscc {
    $onPath = Get-Command 'iscc.exe' -ErrorAction SilentlyContinue
    if ($onPath) { return $onPath.Source }
    foreach ($folder in @(${env:ProgramFiles(x86)}, $env:ProgramFiles)) {
        if ($folder) {
            $candidate = Join-Path $folder 'Inno Setup 6\ISCC.exe'
            if (Test-Path $candidate) { return $candidate }
        }
    }
    return $null
}

$iscc = Find-Iscc
if (-not $iscc -and $env:CI) {
    choco install innosetup --no-progress -y
    if ($LASTEXITCODE -ne 0) { throw "Installing Inno Setup failed ($LASTEXITCODE)" }
    $iscc = Find-Iscc
}
if (-not $iscc) { throw 'Inno Setup 6 (ISCC.exe) was not found. Install it from https://jrsoftware.org/isinfo.php' }

New-Item -ItemType Directory -Force $OutputDir | Out-Null
$output = Resolve-Path $OutputDir

Write-Host "Building the installer for $Version with $iscc"
& $iscc /Q `
    "/DAppVersion=$Version" `
    "/DVst3Dir=$($vst3.FullName)" `
    "/DAaxDir=$($aax.FullName)" `
    "/DStandaloneExe=$($exe.FullName)" `
    "/DOutputDir=$output" `
    (Join-Path $PSScriptRoot 'PreDrop.iss')
if ($LASTEXITCODE -ne 0) { throw "Inno Setup failed ($LASTEXITCODE)" }

$installer = Join-Path $output 'ZandersPreDrop-Windows-x64-Setup.exe'
if (-not (Test-Path $installer)) { throw "Inno Setup made no $installer" }
Write-Host "Built $installer"
