#requires -Version 5.1
[CmdletBinding()]
param([ValidateRange(1,64)][int]$Jobs = 4)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$build = Join-Path $root 'build'
foreach ($tool in 'gcc','g++','dlltool','cmake','ninja','ctest') {
    [void](Get-Command $tool -CommandType Application -ErrorAction Stop)
}
if ((& gcc -dumpmachine) -notmatch '^x86_64-w64-mingw32') {
    throw 'Use a native Windows x64 MinGW-w64 toolchain.'
}
New-Item -ItemType Directory -Path $build -Force | Out-Null
$flags = @('-G','Ninja','-DCMAKE_BUILD_TYPE=Release','-DDSR2_DS4_EXPERIMENTAL=OFF')
# A WinLibs GCC specs rule can lose its default executable manifest
# when paths are resolved by the driver. Generate the local fix for tests only.
$rules = @(& gcc -dumpspecs)
$end = [Array]::IndexOf($rules,'*endfile:')
$needle = '%:if-exists(default-manifest.o%s)'
if ($end -ge 0 -and $rules[$end + 1].Contains($needle)) {
    $spec = (Join-Path $build 'exe-manifest.specs').Replace('\','/')
    if ($spec.Contains(' ')) { throw 'Build in a directory without spaces, e.g. C:\src\rdr2-dualsense-plus.' }
    $body = $rules[$end + 1].Replace($needle,'default-manifest.o%s')
    [IO.File]::WriteAllLines($spec,@('*endfile:',$body,''),[Text.Encoding]::ASCII)
    $flags += "-DCMAKE_EXE_LINKER_FLAGS=-specs=$spec"
}
& cmake -S (Join-Path $root 'mod') -B $build @flags
if ($LASTEXITCODE) { throw 'CMake configure failed.' }
& cmake --build $build --parallel $Jobs
if ($LASTEXITCODE) { throw 'Build failed.' }
& ctest --test-dir $build --output-on-failure
if ($LASTEXITCODE) { throw 'Offline tests failed.' }
Write-Host "Core only: $build\DualSenseCore.dll"
Write-Host 'Never install the test_reload folder. Its ScriptHookRDR2.dll is a test double.'
