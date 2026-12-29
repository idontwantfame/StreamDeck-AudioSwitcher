param(
    [ValidateSet("Release", "Debug")]
    [string]$Configuration = "Release",
    [string]$BuildDir = "build",
    [string]$DistDir = "dist",
    [string]$VersionBuild = "",
    [switch]$SkipMsvcEnvInit
)

$ErrorActionPreference = "Stop"

function Invoke-Checked([string]$FilePath, [string[]]$Arguments) {
    & $FilePath @Arguments
    if ($LASTEXITCODE -ne 0) {
        throw "Command failed ($LASTEXITCODE): $FilePath $($Arguments -join ' ')"
    }
}

function Get-NativeWindowsCMake {
    $cmakeCmd = Get-Command cmake -ErrorAction SilentlyContinue
    $cmakeFromPath = $null
    if ($cmakeCmd) {
        $cmakeFromPath = $cmakeCmd.Source
    }
    if ($cmakeFromPath -and $cmakeFromPath -notmatch "\\msys64\\") {
        return $cmakeFromPath
    }

    $candidates = @(
        "$env:ProgramFiles\CMake\bin\cmake.exe",
        "${env:ProgramFiles(x86)}\CMake\bin\cmake.exe"
    )
    foreach ($candidate in $candidates) {
        if (Test-Path $candidate) {
            return $candidate
        }
    }

    if ($cmakeFromPath) {
        return $cmakeFromPath
    }
    throw "cmake.exe not found. Install Kitware CMake."
}

function Initialize-MsvcEnvironment {
    $vswhere = Join-Path ${env:ProgramFiles(x86)} "Microsoft Visual Studio\Installer\vswhere.exe"
    if (-not (Test-Path $vswhere)) {
        throw "vswhere.exe not found at '$vswhere'. Install Visual Studio 2022 Build Tools."
    }

    $vsPath = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
    if (-not $vsPath) {
        throw "No Visual Studio installation with C++ build tools was found."
    }

    $vsDevCmd = Join-Path $vsPath "Common7\Tools\VsDevCmd.bat"
    if (-not (Test-Path $vsDevCmd)) {
        throw "VsDevCmd.bat not found at '$vsDevCmd'."
    }

    $envDump = & cmd.exe /s /c "`"$vsDevCmd`" -arch=x64 -host_arch=x64 >nul && set"
    foreach ($line in $envDump) {
        if ($line -match "^([^=]+)=(.*)$") {
            Set-Item -Path "Env:$($matches[1])" -Value $matches[2]
        }
    }
}

function Remove-IncompatibleBuildDir([string]$BuildDirPath) {
    $cachePath = Join-Path $BuildDirPath "CMakeCache.txt"
    if (-not (Test-Path $cachePath)) {
        return
    }

    $cache = Get-Content $cachePath -Raw
    $needsClean = $false
    if ($cache -match "CMAKE_CXX_COMPILER:FILEPATH=.*\\msys64\\") {
        $needsClean = $true
    }
    if ($cache -match "CMAKE_GENERATOR:INTERNAL=MinGW Makefiles") {
        $needsClean = $true
    }
    if ($cache -match "/home/") {
        $needsClean = $true
    }
    if ($cache -match "CMAKE_HOME_DIRECTORY:INTERNAL=/") {
        $needsClean = $true
    }
    if ($needsClean) {
        Write-Host "Removing incompatible build directory '$BuildDirPath'..."
        Remove-Item -Recurse -Force $BuildDirPath
    }
}

$repoRoot = Split-Path -Parent $PSScriptRoot
$pluginId = "com.fredemmott.audiooutputswitch.sdPlugin"
$packageName = "com.fredemmott.audiooutputswitch.streamDeckPlugin"
$stageDir = Join-Path $repoRoot "$BuildDir\stage\$pluginId"
$packagePath = Join-Path $repoRoot "$DistDir\$packageName"
$buildDirPath = Join-Path $repoRoot $BuildDir

Push-Location $repoRoot
try {
    if (-not $SkipMsvcEnvInit) {
        Initialize-MsvcEnvironment
    }
    $cmakeExe = Get-NativeWindowsCMake
    Remove-IncompatibleBuildDir -BuildDirPath $buildDirPath

    $configureArgs = @(
        "-S", ".",
        "-B", $BuildDir,
        "-G", "Ninja",
        "-DCMAKE_BUILD_TYPE=$Configuration",
        "-DCMAKE_CXX_SCAN_FOR_MODULES=OFF",
        "-DCMAKE_INSTALL_PREFIX=$stageDir"
    )
    if ($VersionBuild) {
        $configureArgs += "-DVERSION_BUILD=$VersionBuild"
    }

    Invoke-Checked $cmakeExe $configureArgs
    Invoke-Checked $cmakeExe @("--build", $BuildDir)
    $ctest = Join-Path (Split-Path $cmakeExe) "ctest.exe"
    Invoke-Checked $ctest @("--test-dir", $BuildDir, "-C", $Configuration, "--output-on-failure", "-R", "^device-matching$", "--no-tests=error")
    if (Test-Path $stageDir) {
        Remove-Item -Recurse -Force $stageDir
    }
    Invoke-Checked $cmakeExe @("--install", $BuildDir)
    Invoke-Checked $cmakeExe @("-E", "make_directory", $DistDir)
    Invoke-Checked $cmakeExe @("-E", "chdir", "$BuildDir\stage", $cmakeExe, "-E", "tar", "cf", $packagePath, "--format=zip", $pluginId)
    Write-Host "Created package: $packagePath"
}
finally {
    Pop-Location
}
