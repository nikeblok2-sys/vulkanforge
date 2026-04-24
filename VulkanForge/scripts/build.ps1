param(
    [string]$Configuration = "Debug"
)

$ErrorActionPreference = "Stop"

$projectRoot = Split-Path -Parent $PSScriptRoot
$buildDir = Join-Path $projectRoot "build"

$env:VULKAN_SDK = "C:\VulkanSDK\1.4.341.1"
$toolRoot = if (Test-Path "C:\Program1") { "C:\Program1" } elseif (Test-Path "C:\Program") { "C:\Program" } else { throw "Visual Studio tool root not found." }
$cmake = Join-Path $toolRoot "Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"
$ninja = Join-Path $toolRoot "Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja\ninja.exe"
$vsDevCmd = Join-Path $toolRoot "Common7\Tools\VsDevCmd.bat"

if (!(Test-Path $cmake)) {
    throw "cmake.exe not found: $cmake"
}

if (!(Test-Path $vsDevCmd)) {
    throw "VsDevCmd.bat not found: $vsDevCmd"
}

New-Item -ItemType Directory -Force -Path $buildDir | Out-Null

$command = @(
    "call `"$vsDevCmd`" -arch=x64",
    "&& `"$cmake`" -S `"$projectRoot`" -B `"$buildDir`" -G Ninja -DCMAKE_BUILD_TYPE=$Configuration -DCMAKE_MAKE_PROGRAM=`"$ninja`"",
    "&& `"$cmake`" --build `"$buildDir`" --config $Configuration"
) -join " "

cmd.exe /c $command
