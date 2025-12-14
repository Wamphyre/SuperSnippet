<#
.SYNOPSIS
    Script de automatización de compilación para SuperSnippet en Windows.
    Realiza comprobaciones, descarga dependencias (vía CMake) y compila el proyecto.

.DESCRIPTION
    Este script requiere CMake y un compilador de C++ (Visual Studio recomendado).
    1. Comprueba si CMake está en el PATH.
    2. Crea directorio de construcción.
    3. Descarga automáticamente ImGui y SQLite.
    4. Compila en modo Release.
    5. Mueve el ejecutable a /dist.
    6. Ofrece limpiar archivos temporales.
#>

Write-Host "SuperSnippet Auto-Builder for Windows" -ForegroundColor Cyan
Write-Host "====================================="

# 1. Autocomprobación de Dependencias
Write-Host "[1/5] Checking Dependencies..."
if (Get-Command "cmake" -ErrorAction SilentlyContinue) {
    $cmakeVersion = cmake --version | Select-Object -First 1
    Write-Host "    [OK] Found $cmakeVersion" -ForegroundColor Green
} else {
    Write-Host "    [ERROR] CMake not found!" -ForegroundColor Red
    Write-Host "    Please install CMake (https://cmake.org/download/) and add it to PATH." -ForegroundColor Yellow
    exit 1
}

# Comprobación básica de compilador (indirecta)
# No es infalible, pero avisa si no hay VS o GCC típicos
$hasCl = Get-Command "cl" -ErrorAction SilentlyContinue
$hasGcc = Get-Command "g++" -ErrorAction SilentlyContinue
if (-not ($hasCl -or $hasGcc)) {
    Write-Warning "    [WARN] No standard C++ compiler (cl.exe or g++) detected in PATH."
    Write-Warning "    CMake might verify this later, but ensure Visual Studio C++ is installed."
} else {
    Write-Host "    [OK] Compiler detected in PATH." -ForegroundColor Green
}

# 2. Preparación del Entorno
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

Push-Location $buildDir

# 3. Configuración y Descarga de Dependencias
Write-Host "`n[3/5] Configuring Project & Fetching Dependencies..."
Write-Host "      (This may take a few minutes as it downloads ImGui/SQLite)..." -ForegroundColor Yellow

try {
    # Usamos shell execute para capturar mejor errores si cmake falla catastróficamente
    $process = Start-Process -FilePath "cmake" -ArgumentList ".." -PassThru -NoNewWindow -Wait
    if ($process.ExitCode -ne 0) {
        throw "CMake Configuration failed with exit code $($process.ExitCode)."
    }
} catch {
    Write-Host "    [ERROR] Configuration failed." -ForegroundColor Red
    Write-Host "    Check if you have Visual Studio installed with 'Desktop development with C++'." -ForegroundColor Red
    Pop-Location
    exit 1
}

# 4. Compilación
Write-Host "`n[4/5] Building Project (Release Mode)..."
try {
    $buildProcess = Start-Process -FilePath "cmake" -ArgumentList "--build . --config Release" -PassThru -NoNewWindow -Wait
    if ($buildProcess.ExitCode -ne 0) {
        throw "Build failed."
    }
} catch {
    Write-Host "    [ERROR] Compilation failed." -ForegroundColor Red
    Pop-Location
    exit 1
}

# 5. Organización y Limpieza
Write-Host "`n[5/5] Finalizing..."

# Buscar el ejecutable donde sea que CMake lo haya puesto
$exeFiles = Get-ChildItem -Recurse -Filter "SuperSnippet.exe"
if ($exeFiles) {
    $exePath = $exeFiles[0].FullName
    Copy-Item $exePath -Destination "../$distDir"
    Write-Host "    [SUCCESS] Executable copied to $distDir/SuperSnippet.exe" -ForegroundColor Green
} else {
    Write-Host "    [ERROR] Compiled successfully but could not find SuperSnippet.exe" -ForegroundColor Red
}

Pop-Location

# Auto-Limpieza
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
