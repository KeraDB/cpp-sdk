# KeraDB vs SQLite Benchmark Build Script for Windows
# This script downloads SQLite amalgamation and builds the benchmark

param(
    [switch]$Clean,
    [switch]$Run
)

$ErrorActionPreference = "Stop"
$scriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$buildDir = Join-Path $scriptDir "build"
$sqliteDir = Join-Path $buildDir "sqlite"

Write-Host "========================================" -ForegroundColor Cyan
Write-Host "KeraDB vs SQLite Benchmark Builder" -ForegroundColor Cyan
Write-Host "========================================" -ForegroundColor Cyan

# Clean if requested
if ($Clean -and (Test-Path $buildDir)) {
    Write-Host "`nCleaning build directory..." -ForegroundColor Yellow
    Remove-Item -Recurse -Force $buildDir
}

# Create build directory
if (-not (Test-Path $buildDir)) {
    New-Item -ItemType Directory -Path $buildDir | Out-Null
}

# Download SQLite if needed
$sqliteZip = Join-Path $buildDir "sqlite-amalgamation.zip"
$sqliteC = Join-Path $sqliteDir "sqlite3.c"

if (-not (Test-Path $sqliteC)) {
    Write-Host "`nDownloading SQLite amalgamation..." -ForegroundColor Yellow
    
    if (-not (Test-Path $sqliteDir)) {
        New-Item -ItemType Directory -Path $sqliteDir | Out-Null
    }
    
    # Download SQLite amalgamation (version 3.44.2)
    $sqliteUrl = "https://www.sqlite.org/2024/sqlite-amalgamation-3450000.zip"
    
    try {
        Invoke-WebRequest -Uri $sqliteUrl -OutFile $sqliteZip
    } catch {
        Write-Host "Failed to download SQLite. Trying alternative URL..." -ForegroundColor Yellow
        $sqliteUrl = "https://www.sqlite.org/2023/sqlite-amalgamation-3440200.zip"
        Invoke-WebRequest -Uri $sqliteUrl -OutFile $sqliteZip
    }
    
    # Extract
    Write-Host "Extracting SQLite..." -ForegroundColor Yellow
    Expand-Archive -Path $sqliteZip -DestinationPath $buildDir -Force
    
    # Move files from nested folder
    $extractedDir = Get-ChildItem -Path $buildDir -Directory | Where-Object { $_.Name -like "sqlite-amalgamation-*" } | Select-Object -First 1
    if ($extractedDir) {
        Copy-Item -Path (Join-Path $extractedDir.FullName "*") -Destination $sqliteDir -Force
        Remove-Item -Recurse -Force $extractedDir.FullName
    }
    
    Remove-Item -Force $sqliteZip
    Write-Host "SQLite downloaded and extracted." -ForegroundColor Green
}

# Check for KeraDB library
$keradbLib = Join-Path $scriptDir "..\..\target\release\keradb.dll"
$keradbLibAlt = Join-Path $scriptDir "..\..\target\release\keradb.lib"

if (-not (Test-Path $keradbLib) -and -not (Test-Path $keradbLibAlt)) {
    Write-Host "`nKeraDB library not found. Building..." -ForegroundColor Yellow
    Push-Location (Join-Path $scriptDir "..\..\keradb")
    cargo build --release
    Pop-Location
}

# Find compiler
$vsPath = ""
$compilers = @(
    "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat",
    "C:\Program Files\Microsoft Visual Studio\2022\Professional\VC\Auxiliary\Build\vcvars64.bat",
    "C:\Program Files\Microsoft Visual Studio\2022\Enterprise\VC\Auxiliary\Build\vcvars64.bat",
    "C:\Program Files (x86)\Microsoft Visual Studio\2019\Community\VC\Auxiliary\Build\vcvars64.bat"
)

foreach ($comp in $compilers) {
    if (Test-Path $comp) {
        $vsPath = $comp
        break
    }
}

# Try cl.exe directly
$useDirectCl = $false
try {
    $clCheck = Get-Command cl.exe -ErrorAction SilentlyContinue
    if ($clCheck) {
        $useDirectCl = $true
    }
} catch { }

# Try g++ as fallback
$useGpp = $false
if (-not $vsPath -and -not $useDirectCl) {
    try {
        $gppCheck = Get-Command g++.exe -ErrorAction SilentlyContinue
        if ($gppCheck) {
            $useGpp = $true
        }
    } catch { }
}

if (-not $vsPath -and -not $useDirectCl -and -not $useGpp) {
    Write-Host "No C++ compiler found. Please install Visual Studio or MinGW." -ForegroundColor Red
    exit 1
}

# Compile benchmark
$benchmarkSrc = Join-Path $scriptDir "examples\benchmark.cpp"
$benchmarkExe = Join-Path $buildDir "benchmark.exe"
$keradbInclude = Join-Path $scriptDir "..\..\include"
$keradbLibDir = Join-Path $scriptDir "..\..\target\release"

Write-Host "`nCompiling benchmark..." -ForegroundColor Yellow

if ($useGpp) {
    # Use g++
    $cmd = @(
        "g++",
        "-O2",
        "-std=c++11",
        "-I`"$keradbInclude`"",
        "-I`"$sqliteDir`"",
        "-o", "`"$benchmarkExe`"",
        "`"$benchmarkSrc`"",
        "`"$sqliteDir\sqlite3.c`"",
        "-L`"$keradbLibDir`"",
        "-lkeradb",
        "-lpthread"
    ) -join " "
    
    Write-Host "Using g++..." -ForegroundColor Cyan
    Invoke-Expression $cmd
} elseif ($useDirectCl) {
    # Use cl.exe directly
    Push-Location $buildDir
    $cmd = @(
        "cl.exe",
        "/EHsc",
        "/O2",
        "/std:c++14",
        "/I`"$keradbInclude`"",
        "/I`"$sqliteDir`"",
        "/Fe:`"$benchmarkExe`"",
        "`"$benchmarkSrc`"",
        "`"$sqliteDir\sqlite3.c`"",
        "/link",
        "/LIBPATH:`"$keradbLibDir`"",
        "keradb.dll.lib"
    ) -join " "
    
    Write-Host "Using cl.exe..." -ForegroundColor Cyan
    Invoke-Expression $cmd
    Pop-Location
} else {
    # Use Visual Studio
    $compileScript = @"
call "$vsPath"
cd /d "$buildDir"
cl.exe /EHsc /O2 /std:c++14 /I"$keradbInclude" /I"$sqliteDir" /Fe:"$benchmarkExe" "$benchmarkSrc" "$sqliteDir\sqlite3.c" /link /LIBPATH:"$keradbLibDir" keradb.dll.lib
"@
    
    $batchFile = Join-Path $buildDir "compile.bat"
    $compileScript | Out-File -FilePath $batchFile -Encoding ascii
    
    Write-Host "Using Visual Studio..." -ForegroundColor Cyan
    cmd.exe /c $batchFile
}

if (Test-Path $benchmarkExe) {
    Write-Host "`nBenchmark compiled successfully!" -ForegroundColor Green
    Write-Host "Executable: $benchmarkExe" -ForegroundColor Cyan
    
    if ($Run) {
        Write-Host "`n" -ForegroundColor White
        
        # Copy DLL to build directory
        $keradbDll = Join-Path $keradbLibDir "keradb.dll"
        if (Test-Path $keradbDll) {
            Copy-Item -Path $keradbDll -Destination $buildDir -Force
        }
        
        Push-Location $buildDir
        & $benchmarkExe
        Pop-Location
    } else {
        Write-Host "`nTo run the benchmark:" -ForegroundColor Yellow
        Write-Host "  cd $buildDir" -ForegroundColor White
        Write-Host "  .\benchmark.exe" -ForegroundColor White
    }
} else {
    Write-Host "`nCompilation failed!" -ForegroundColor Red
    exit 1
}
