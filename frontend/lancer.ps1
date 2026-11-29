# Compile et lance le frontend (ou ses tests). Aucun accent dans ce fichier : PowerShell 5 lit mal l'UTF-8 sans BOM.
# Usage : .\lancer.ps1   |   .\lancer.ps1 -Tests   |   .\lancer.ps1 -Qt "C:\Qt\6.11.1\mingw_64" -Mingw "C:\Qt\Tools\mingw1310_64"
param(
    [string]$Qt = "",
    [string]$Mingw = "",
    [switch]$Tests
)

$ErrorActionPreference = "Stop"
$racine = "C:\Qt"

# 1. Qt : la version la plus recente trouvee dans C:\Qt, sauf si -Qt est donne
if (-not $Qt) {
    $version = Get-ChildItem $racine -Directory -ErrorAction SilentlyContinue |
        Where-Object { $_.Name -match '^\d+\.\d+\.\d+$' -and (Test-Path (Join-Path $_.FullName "mingw_64")) } |
        Sort-Object { [version]$_.Name } -Descending | Select-Object -First 1
    if (-not $version) { throw "Qt (MinGW 64 bits) introuvable dans $racine. Utilisez -Qt <dossier mingw_64>." }
    $Qt = Join-Path $version.FullName "mingw_64"
}
if (-not (Test-Path $Qt)) { throw "Dossier Qt introuvable : $Qt" }

# 2. Le MinGW fourni par Qt (le meme que celui qui a compile Qt), sauf si -Mingw est donne
if (-not $Mingw) {
    $m = Get-ChildItem (Join-Path $racine "Tools") -Directory -Filter "mingw*_64" -ErrorAction SilentlyContinue |
        Sort-Object Name -Descending | Select-Object -First 1
    if ($m) { $Mingw = $m.FullName }
}
if (-not $Mingw -or -not (Test-Path (Join-Path $Mingw "bin\g++.exe"))) {
    throw "MinGW de Qt introuvable (cherche dans $racine\Tools). Installez-le avec l'installeur de Qt, ou utilisez -Mingw <dossier>."
}

# 3. PATH : DLL de Qt, MinGW, et les outils CMake / Ninja de Qt s'ils existent
$dossiers = @("$Qt\bin", "$Mingw\bin", "$racine\Tools\CMake_64\bin", "$racine\Tools\Ninja") | Where-Object { Test-Path $_ }
$env:PATH = ($dossiers -join ";") + ";" + $env:PATH

Write-Host "Qt     : $Qt"
Write-Host "MinGW  : $Mingw"

# 4. Configuration, compilation, puis lancement
$build = "build\mingw-debug"
cmake -S . -B $build -G Ninja -DCMAKE_BUILD_TYPE=Debug "-DCMAKE_PREFIX_PATH=$Qt" "-DCMAKE_CXX_COMPILER=$Mingw\bin\g++.exe"
if ($LASTEXITCODE -ne 0) { throw "La configuration a echoue (voir les messages ci-dessus)." }
cmake --build $build
if ($LASTEXITCODE -ne 0) { throw "La compilation a echoue (voir les messages ci-dessus)." }

if ($Tests) {
    ctest --test-dir $build --output-on-failure
} else {
    & ".\$build\rasende_roboter.exe"
}
