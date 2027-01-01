# Builds the official `av` from the Aevium sources (compiler/main.av) with a seed (a ready-made `av`). Run it
# from anywhere, in PowerShell.
#     powershell -ExecutionPolicy Bypass -File bootstrap\build.ps1           # the seed builds bin\av.exe
#     powershell -ExecutionPolicy Bypass -File bootstrap\build.ps1 -Check    # then bin\av.exe builds it again: same bytes?
#   (a seed older than the sources may make a first bin\av.exe that differs from what that one makes of itself:
#   -Check then installs the second one and wants a third build to equal it)
param([switch]$Check)
$ErrorActionPreference = "Stop"
$tag = "v0.11.2"
$root = Split-Path -Parent $PSScriptRoot
Set-Location $root

if (-not [Environment]::Is64BitOperatingSystem -or $env:PROCESSOR_ARCHITECTURE -ne "AMD64") {
    Write-Error "no seed for this Windows ($env:PROCESSOR_ARCHITECTURE): the Windows seed is for x86-64"
}
$flags = @("-t", "x86", "--arch", "x86_64", "--os", "windows")

function Get-Sha([string]$file) { (Get-FileHash -Algorithm SHA256 $file).Hash.ToLower() }

if ($env:AV_SEED) {
    $seed = $env:AV_SEED
    Write-Host "seed: $seed (AV_SEED, not checked)"
} else {
    $seed = Join-Path $root "bootstrap\windows-x86_64\av.exe"
    if (-not (Test-Path $seed)) {
        $url = "https://github.com/3zsDev/aevium/releases/download/$tag/av-windows-x86_64.exe"
        Write-Host "seed: downloading $url"
        New-Item -ItemType Directory -Force (Split-Path $seed) | Out-Null
        [Net.ServicePointManager]::SecurityProtocol = [Net.ServicePointManager]::SecurityProtocol -bor [Net.SecurityProtocolType]::Tls12
        $ProgressPreference = "SilentlyContinue"
        Invoke-WebRequest -UseBasicParsing -Uri $url -OutFile "$seed.part"
        Move-Item -Force "$seed.part" $seed
    }
    $want = $null
    foreach ($line in Get-Content (Join-Path $root "bootstrap\SHA256SUMS")) {
        $parts = $line -split "\s+"
        if ($parts.Length -ge 2 -and $parts[1] -eq "windows-x86_64/av.exe") { $want = $parts[0] }
    }
    $got = Get-Sha $seed
    if ($got -ne $want) { Write-Error "$seed does not match bootstrap\SHA256SUMS (sha256 $got, expected $want); remove it to download it again" }
    Write-Host "seed: $seed (sha256 $got, checked)"
}

$work = Join-Path ([IO.Path]::GetTempPath()) ("av-build-" + [Guid]::NewGuid().ToString("N").Substring(0, 8))
New-Item -ItemType Directory -Force $work | Out-Null

# Invoke-AvBuild <av> <folder>: <av> builds compiler/main.av into <folder>\main.exe (the build cache off, as in
# the verified self-builds)
function Invoke-AvBuild([string]$av, [string]$out) {
    Write-Host "$av builds compiler/main.av ($($flags -join ' ')) ..."
    $env:AEVIUM_CACHE = "0"
    # Windows PowerShell turns a native program's stderr into errors when its output is redirected, as over
    # ssh: not fatal here, the exit code decides
    $ErrorActionPreference = "Continue"
    & $av build compiler/main.av @flags -o $out --no-color
    $code = $LASTEXITCODE
    $ErrorActionPreference = "Stop"
    Remove-Item Env:AEVIUM_CACHE
    if ($code -ne 0 -or -not (Test-Path (Join-Path $out "main.exe"))) { Write-Error "the build failed (exit $code)" }
}

try {
    Invoke-AvBuild $seed (Join-Path $work "a")
    New-Item -ItemType Directory -Force (Join-Path $root "bin") | Out-Null
    $official = Join-Path $root "bin\av.exe"
    Copy-Item -Force (Join-Path $work "a\main.exe") $official
    Write-Host "bin\av.exe: sha256 $(Get-Sha $official)"
    if ($Check) {
        Invoke-AvBuild $official (Join-Path $work "b")
        $again = Get-Sha (Join-Path $work "b\main.exe")
        if ($again -eq (Get-Sha $official)) {
            Write-Host "fixed point: bin\av.exe builds itself, the same bytes"
        } else {
            Write-Host "bin\av.exe built itself into different bytes (the seed is older than the sources): one more round"
            Copy-Item -Force (Join-Path $work "b\main.exe") $official
            Write-Host "bin\av.exe: sha256 $(Get-Sha $official)"
            Invoke-AvBuild $official (Join-Path $work "c")
            $third = Get-Sha (Join-Path $work "c\main.exe")
            if ($third -eq (Get-Sha $official)) {
                Write-Host "fixed point: bin\av.exe builds itself, the same bytes"
            } else {
                Write-Error "bin\av.exe built itself into different bytes again (sha256 $third)"
            }
        }
    }
    & $official version
} finally {
    Remove-Item -Recurse -Force $work -ErrorAction SilentlyContinue
}
