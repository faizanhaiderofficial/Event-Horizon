<#
rebuild.ps1
Usage: .\rebuild.ps1 [-Output main.exe]
This script compiles `main.cpp` using MSYS2 mingw64 g++ and copies SFML DLLs next to the output.
#>
param(
    [string]$Output = "main.exe",
    [string]$MsysPath = "E:\\MYSYS64\\mingw64"
)

function Fail($msg) { Write-Error $msg; exit 1 }

$gpp = Join-Path $MsysPath 'bin\g++.exe'
if (-not (Test-Path $gpp)) { Fail "g++ not found at $gpp. Set `-MsysPath` to your MSYS2 mingw64 path." }

$include = Join-Path $MsysPath 'include'
$lib = Join-Path $MsysPath 'lib'
$bin = Join-Path $MsysPath 'bin'

$srcFiles = @('main.cpp') + (Get-ChildItem -Path "src" -Filter "*.cpp" | ForEach-Object { "src\$_" })
foreach ($s in $srcFiles) {
    if (-not (Test-Path $s)) { Fail "Source file $s not found." }
}

$args = @(
    '-std=c++17',
    '-I', $include
) + $srcFiles + @(
    '-L', $lib,
    '-lsfml-graphics','-lsfml-window','-lsfml-system','-lsfml-audio','-lsfml-network',
    '-o', $Output
)

Write-Host "Compiling: $gpp $($args -join ' ')"
$p = Start-Process -FilePath $gpp -ArgumentList $args -NoNewWindow -Wait -PassThru
if ($p.ExitCode -ne 0) { Fail "Build failed with exit code $($p.ExitCode)" }

Write-Host "Build succeeded: $Output"

# Copy SFML DLLs from mingw64 bin to current folder
$dllPattern = '*sfml*.dll'
$extraPatterns = @('*openal*.dll','*gcc_s_seh-1.dll','*libstdc++-6.dll')

$copied = 0
foreach ($pat in ,$dllPattern + $extraPatterns) {
    $items = Get-ChildItem -Path $bin -Filter $pat -File -ErrorAction SilentlyContinue
    foreach ($it in $items) {
        Copy-Item -Path $it.FullName -Destination (Join-Path (Get-Location) $it.Name) -Force -ErrorAction SilentlyContinue
        if ($?) { $copied++ }
    }
}

if ($copied -gt 0) { Write-Host "Copied $copied DLL(s) from $bin to $(Get-Location)" } else { Write-Host "No matching SFML DLLs found in $bin to copy." }

Write-Host "Done. Run .\$Output or add $MsysPath\bin to PATH to run without copying DLLs."
