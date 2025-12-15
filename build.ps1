<#
.SYNOPSIS
    Automated build script for SuperSnippet on Windows.
    Performs checks, downloads dependencies (via CMake), and builds the project.

.DESCRIPTION
    This script requires CMake and a C++ compiler (Visual Studio recommended).
    1. Checks if CMake is in PATH.
    2. Creates build directory.
    3. Automatically downloads ImGui and SQLite.
    4. Compiles in Release mode.
    5. Moves the executable to /dist.
    6. Offers to clean temporary files.
#>

Write-Host "SuperSnippet Auto-Builder for Windows" -ForegroundColor Cyan
Write-Host "====================================="

# 1. Dependency Check
Write-Host "[1/5] Checking Dependencies..."
if (Get-Command "cmake" -ErrorAction SilentlyContinue) {
    $cmakeVersion = cmake --version | Select-Object -First 1
    Write-Host "    [OK] Found $cmakeVersion" -ForegroundColor Green
} else {
    Write-Host "    [ERROR] CMake not found!" -ForegroundColor Red
    Write-Host "    Please install CMake (https://cmake.org/download/) and add it to PATH." -ForegroundColor Yellow
    exit 1
}

# Basic compiler check (indirect)
# Not foolproof, but warns if common compilers are missing
$hasCl = Get-Command "cl" -ErrorAction SilentlyContinue
$hasGcc = Get-Command "g++" -ErrorAction SilentlyContinue
if (-not ($hasCl -or $hasGcc)) {
    Write-Warning "    [WARN] No standard C++ compiler (cl.exe or g++) detected in PATH."
    Write-Warning "    CMake might verify this later, but ensure Visual Studio C++ is installed."
} else {
    Write-Host "    [OK] Compiler detected in PATH." -ForegroundColor Green
}

# 2. Environment Preparation
Write-Host "`n[2/5] Preparing Build Environment..."
$buildDir = "build"
$distDir = "dist"

if (Test-Path $buildDir) {
    Write-Host "    Cleaning previous build directory..." -ForegroundColor Gray
    Remove-Item -Recurse -Force $buildDir
}
if (Test-Path $distDir) {
    Remove-Item -Recurse -Force $distDir
}

New-Item -ItemType Directory -Force -Path $buildDir | Out-Null
New-Item -ItemType Directory -Force -Path $distDir | Out-Null

# 3. Configuration & Dependency Fetching
Write-Host "`n[3/5] Configuring Project & Fetching Dependencies..."
Write-Host "      (This may take a few minutes as it downloads ImGui/SQLite)..." -ForegroundColor Yellow

try {
    # Use -S (source) and -B (build) to avoid changing directories
    $process = Start-Process -FilePath "cmake" -ArgumentList "-S . -B $buildDir" -PassThru -NoNewWindow -Wait
    if ($process.ExitCode -ne 0) {
        throw "CMake Configuration failed with exit code $($process.ExitCode)."
    }
} catch {
    Write-Host "    [ERROR] Configuration failed." -ForegroundColor Red
    Write-Host "    Check if you have Visual Studio installed with 'Desktop development with C++'." -ForegroundColor Red
    exit 1
}

# 4. Compilation
Write-Host "`n[4/5] Building Project (Release Mode)..."
try {
    $buildProcess = Start-Process -FilePath "cmake" -ArgumentList "--build $buildDir --config Release" -PassThru -NoNewWindow -Wait
    if ($buildProcess.ExitCode -ne 0) {
        throw "Build failed."
    }
} catch {
    Write-Host "    [ERROR] Compilation failed." -ForegroundColor Red
    exit 1
}

# 5. Organization and Cleanup
Write-Host "`n[5/5] Finalizing..."

# Find the executable in the build directory
$exeFiles = Get-ChildItem -Path $buildDir -Recurse -Filter "SuperSnippet.exe"
if ($exeFiles) {
    $exePath = $exeFiles[0].FullName
    Copy-Item $exePath -Destination "$distDir/SuperSnippet.exe"
    Write-Host "    [SUCCESS] Executable copied to $distDir/SuperSnippet.exe" -ForegroundColor Green
} else {
    Write-Host "    [ERROR] Compiled successfully but could not find SuperSnippet.exe" -ForegroundColor Red
}

# Auto-Cleanup
Write-Host "`nCleanup Question:"
$response = Read-Host "Do you want to delete the '$buildDir' folder (temporary files)? (Y/N)"
if ($response -match "^[Yy]") {
    Remove-Item -Recurse -Force $buildDir
    Write-Host "    Cleaned up build artifacts." -ForegroundColor Green
}

Write-Host "`n====================================="
Write-Host "Build process finished." -ForegroundColor Cyan
Write-Host "You can run the app from: .\$distDir\SuperSnippet.exe"
Write-Host "====================================="
pause
