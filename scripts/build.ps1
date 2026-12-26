#requires -Version 7.0
<#
.SYNOPSIS
Build and test the Windows x64 game with MSVC and CMake.
.DESCRIPTION
Uses the current developer shell, a custom Visual Studio installation, or
vswhere. The build directory is local to the project.
.PARAMETER Configuration
Release (default) or Debug.
.PARAMETER VsRoot
The Visual Studio directory that contains VC and Common7.
.PARAMETER Target
An optional CMake target. By default build everything and run CTest.
.PARAMETER NoTests
Configure without test binaries.
.EXAMPLE
pwsh -File scripts/build.ps1
.EXAMPLE
pwsh -File scripts/build.ps1 -VsRoot 'F:\Microsoft Visual Studio\2022\Community' -Configuration Debug
.NOTES
Exit status 0 for success, 1 for setup, build or test errors.
#>
param(
    [ValidateSet('Debug','Release')][string]$Configuration='Release',
    [string]$VsRoot='',
    [string]$Target='',
    [switch]$NoTests,
    [Alias('h','-help')][switch]$Help
)
$ErrorActionPreference='Stop'
if ($Help) {Get-Help -Full -Name $PSCommandPath; exit 0}
$root=Split-Path -Parent $PSScriptRoot
$dir=Join-Path $root ".build/$Configuration"
if (!$VsRoot) { $VsRoot=$env:VSINSTALLDIR }
if (!$VsRoot) {
    $vswhere="${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
    if(Test-Path -LiteralPath $vswhere){
        $VsRoot=& $vswhere -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
    }
}
if (!$VsRoot -and (Test-Path -LiteralPath 'F:\Microsoft Visual Studio\2022\Community')){
    $VsRoot='F:\Microsoft Visual Studio\2022\Community'
}
if(!$VsRoot) {throw 'Specify -VsRoot pointing to a Visual Studio installation with the C++ tools.'}
$tools=Get-ChildItem -LiteralPath (Join-Path $VsRoot 'VC/Tools/MSVC') -Directory |
    Where-Object {Test-Path -LiteralPath (Join-Path $_.FullName 'bin/Hostx64/x64/cl.exe')} |
    Sort-Object {[version]$_.Name} -Descending | Select-Object -First 1 -ExpandProperty FullName
$kits=(Get-ItemProperty -LiteralPath 'HKLM:\SOFTWARE\Microsoft\Windows Kits\Installed Roots' -ErrorAction SilentlyContinue).KitsRoot10
if(!$kits) {$kits="${env:ProgramFiles(x86)}\Windows Kits\10"}
$sdk=Get-ChildItem -LiteralPath "$kits/Include" -Directory |
    Where-Object {Test-Path -LiteralPath "$kits/Lib/$($_.Name)/um/x64/kernel32.lib"} |
    Sort-Object {[version]$_.Name} -Descending | Select-Object -First 1 -ExpandProperty Name
if(!$tools -or !$sdk) {throw 'The Windows SDK and x64 MSVC are required.'}
$ninja=Join-Path $VsRoot 'Common7/IDE/CommonExtensions/Microsoft/CMake/Ninja'
$oldPath=$env:Path
$oldInclude=$env:INCLUDE
$oldLib=$env:LIB
try {
    $env:Path="$tools\bin\Hostx64\x64;$kits\bin\$sdk\x64;$ninja;$env:Path"
    $env:INCLUDE="$tools\include;$kits\Include\$sdk\ucrt;$kits\Include\$sdk\um;$kits\Include\$sdk\shared;$kits\Include\$sdk\winrt"
    $env:LIB="$tools\lib\x64;$kits\Lib\$sdk\um\x64;$kits\Lib\$sdk\ucrt\x64"
    $generator=if (Get-Command ninja -ErrorAction SilentlyContinue) {'Ninja'} else {'NMake Makefiles'}
    $testing=if($NoTests){'OFF'}else{'ON'}
    Write-Host "Sunken Bell | Windows x64 | $Configuration | $generator | SDK $sdk"
    & cmake -S $root -B $dir -G $generator "-DCMAKE_BUILD_TYPE=$Configuration" "-DBUILD_TESTING=$testing" "-DCMAKE_CXX_COMPILER=cl.exe"
    if($LASTEXITCODE){throw 'CMake configuration failed.'}
    $arguments=@('--build',$dir)
    if($Target){$arguments+=@('--target',$Target)}
    & cmake @arguments
    if($LASTEXITCODE){throw 'Compilation failed.'}
    if(!$NoTests -and !$Target){
        & ctest --test-dir $dir --output-on-failure
        if($LASTEXITCODE){throw 'Verification failed.'}
    }
}
finally {
    $env:Path=$oldPath
    $env:INCLUDE=$oldInclude
    $env:LIB=$oldLib
}
