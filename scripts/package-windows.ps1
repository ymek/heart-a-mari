param(
    [string]$BuildDir = "build",
    [string]$OutputDir = "dist"
)

$ErrorActionPreference = "Stop"
$Root = Split-Path -Parent $PSScriptRoot
$ResolvedBuild = Join-Path $Root $BuildDir
$ResolvedOut = Join-Path $Root $OutputDir
New-Item -ItemType Directory -Force -Path $ResolvedOut | Out-Null

$Candidates = @(
    (Join-Path $ResolvedBuild "heart-a-mari.scr"),
    (Join-Path $ResolvedBuild "Release\heart-a-mari.scr"),
    (Join-Path $ResolvedBuild "Debug\heart-a-mari.scr")
)
$Artifact = $Candidates | Where-Object { Test-Path $_ } | Select-Object -First 1
if (-not $Artifact) {
    throw "Missing Windows .scr artifact. Build on Windows first."
}

$StageDir = Join-Path $ResolvedOut "windows"
New-Item -ItemType Directory -Force -Path $StageDir | Out-Null
Copy-Item $Artifact (Join-Path $StageDir "heart-a-mari.scr") -Force
@"
Copy heart-a-mari.scr into %WINDIR%\System32 (or SysWOW64 for 32-bit compatibility).
Then open Screen Saver Settings, select heart-a-mari, and click Settings to configure it.
"@ | Set-Content -Encoding UTF8 (Join-Path $StageDir "INSTALL.txt")

$ZipPath = Join-Path $ResolvedOut "heart-a-mari-windows.zip"
if (Test-Path $ZipPath) { Remove-Item $ZipPath -Force }
Compress-Archive -Path (Join-Path $StageDir "*") -DestinationPath $ZipPath
Write-Host "Packaged Windows release to $ZipPath"
