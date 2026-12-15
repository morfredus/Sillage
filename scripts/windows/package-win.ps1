# SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
# Builds the Windows packages in dist/:
#   sillage-<version>-win64-portable.zip  (a self-contained folder: unzip and run)
#   sillage-<version>-win64-setup.exe     (Inno Setup 6 installer, when ISCC.exe is found)
#
# Usage: powershell -ExecutionPolicy Bypass -File scripts\windows\package-win.ps1 [-SkipBuild]
# Requirements: MSYS2 UCRT64 with gcc, cmake, ninja, qt6-base and qt6-tools (the workspace toolchain; MSYS2_ROOT
# overrides C:\msys64); Inno Setup 6 for the installer (https://jrsoftware.org/isinfo.php).
param(
    [switch]$SkipBuild,
    # The unzipped "Windows Executable" of ExifTool (exiftool.org): exiftool(-k).exe and the folder exiftool_files.
    [string]$ExifToolDir = (Join-Path $PSScriptRoot "..\..\third_party\exiftool-win")
)

$ErrorActionPreference = "Stop"
$root = (Resolve-Path (Join-Path $PSScriptRoot "..\..")).Path
$version = (Get-Content (Join-Path $root "VERSION") -TotalCount 1).Trim()
if ($version -notmatch '^(\d+\.\d+\.\d+)') { throw "cannot read VERSION: '$version'" }
$versionNum = "$($Matches[1]).0"   # Inno wants four numbers: 1.0.0-rc.1 -> 1.0.0.0

$msys = if ($env:MSYS2_ROOT) { $env:MSYS2_ROOT } else { "C:\msys64" }
$bin = Join-Path $msys "ucrt64\bin"
if (-not (Test-Path (Join-Path $bin "windeployqt6.exe"))) { throw "windeployqt6.exe not found in $bin (MSYS2 UCRT64 with qt6-tools)." }
$env:PATH = "$bin;$env:PATH"

if (-not $SkipBuild) {
    Push-Location $root
    try {
        & cmake --preset mingw-app -DSILLAGE_WERROR=ON
        if ($LASTEXITCODE -ne 0) { throw "CMake configure failed." }
        & cmake --build --preset mingw-app
        if ($LASTEXITCODE -ne 0) { throw "The build failed." }
    } finally { Pop-Location }
}

$build = Join-Path $root "build-mingw-app"
$exe = Join-Path $build "app\sillage.exe"
$cli = Join-Path $build "cli\sillage-cli.exe"
if (-not (Test-Path $exe) -or -not (Test-Path $cli)) { throw "sillage.exe or sillage-cli.exe not found in $build (build first)." }

$dist = Join-Path $root "dist"
$stage = Join-Path $dist "sillage-$version-win64"
if (Test-Path $stage) { Remove-Item -LiteralPath $stage -Recurse -Force }
New-Item -ItemType Directory -Path $stage -Force | Out-Null

# Only what is needed at run time. windeployqt copies the Qt libraries, the platform and style plugins, the TLS plugin
# (the new-version check speaks HTTPS) and the MinGW runtime. The translations of sillage are inside the program; the
# ones of Qt itself (file dialogs, Yes, No, Cancel...) are deployed for each language of the program, and for those only.
Copy-Item $exe $stage
Copy-Item $cli $stage
$languages = @(Get-ChildItem (Join-Path $root "app\i18n") -Filter "sillage_*.ts" | ForEach-Object { $_.BaseName -replace '^sillage_', '' })
$translations = if ($languages.Count -gt 0) { @("--translations", ($languages -join ",")) } else { @("--no-translations") }
& (Join-Path $bin "windeployqt6.exe") @translations --no-opengl-sw --no-system-d3d-compiler --dir $stage (Join-Path $stage "sillage.exe")
if ($LASTEXITCODE -ne 0) { throw "windeployqt6 failed." }
# windeployqt copies the Qt libraries but not the MinGW libraries they need in turn (harfbuzz, freetype, glib, icu, zlib,
# the C++ runtime...). Follow the dependencies of every program, library and plugin of the folder, and copy what is found
# in the MSYS2 folder, until nothing new turns up. Windows' own libraries are not in that folder and are left alone.
$objdump = Join-Path $bin "objdump.exe"
$scanned = @{}
do {
    $added = $false
    foreach ($file in Get-ChildItem $stage -Recurse -Include *.exe, *.dll -File) {
        if ($scanned.ContainsKey($file.FullName)) { continue }
        $scanned[$file.FullName] = $true
        foreach ($line in (& $objdump -p $file.FullName | Select-String '^\s*DLL Name:\s*(\S+)')) {
            $name = $line.Matches[0].Groups[1].Value
            $source = Join-Path $bin $name
            if ((Test-Path $source) -and -not (Test-Path (Join-Path $stage $name))) {
                Copy-Item $source $stage
                $added = $true
            }
        }
    }
} while ($added)
# ExifTool is shipped next to the program, in its own folder (the program looks for exiftool\exiftool.exe). The Windows
# package of exiftool.org names the program "exiftool(-k).exe"; it must be called exiftool.exe and keep exiftool_files beside it.
$exifSource = Get-ChildItem $ExifToolDir -File -ErrorAction SilentlyContinue | Where-Object { $_.Name -match '^exiftool(\(-k\))?\.exe$' } | Select-Object -First 1
if (-not $exifSource -or -not (Test-Path (Join-Path $ExifToolDir "exiftool_files"))) {
    throw "ExifTool not found in ${ExifToolDir}: unzip the Windows Executable of exiftool.org there (exiftool(-k).exe and exiftool_files), or pass -ExifToolDir."
}
$exifStage = Join-Path $stage "exiftool"
New-Item -ItemType Directory -Path $exifStage -Force | Out-Null
Copy-Item $exifSource.FullName (Join-Path $exifStage "exiftool.exe")
Copy-Item (Join-Path $ExifToolDir "exiftool_files") $exifStage -Recurse
Copy-Item (Join-Path $root "LICENSE") (Join-Path $stage "license.txt")
Copy-Item (Join-Path $root "THIRD_PARTY_NOTICES.md") $stage
Copy-Item (Join-Path $root "README.md") $stage
Copy-Item (Join-Path $root "README.fr.md") $stage

# --- installer ---
$iscc = @(
    (Get-Command ISCC.exe -ErrorAction SilentlyContinue).Source,
    "${env:ProgramFiles(x86)}\Inno Setup 6\ISCC.exe",
    "$env:ProgramFiles\Inno Setup 6\ISCC.exe",
    "$env:LOCALAPPDATA\Programs\Inno Setup 6\ISCC.exe"
) | Where-Object { $_ -and (Test-Path $_) } | Select-Object -First 1
if ($iscc) {
    & $iscc "/DAppVersion=$version" "/DAppVersionNum=$versionNum" "/DStageDir=$stage" "/O$dist" `
        "/Fsillage-$version-win64-setup" (Join-Path $root "installer\sillage.iss")
    if ($LASTEXITCODE -ne 0) { throw "ISCC failed." }
} else {
    Write-Warning "Inno Setup 6 not found: installer not built (the portable zip still is)."
}

# --- portable zip: the same folder. The settings live in the registry of the user, and the catalogs in the
# folder "catalog" next to the program (created on first use), so the folder can sit on a USB key.
$zip = Join-Path $dist "sillage-$version-win64-portable.zip"
if (Test-Path $zip) { Remove-Item -LiteralPath $zip -Force }
Compress-Archive -Path $stage -DestinationPath $zip
Write-Host "Packages in ${dist}:"
Get-ChildItem $dist -File | ForEach-Object { Write-Host ("  {0}  ({1:N1} MB)" -f $_.Name, ($_.Length / 1MB)) }
