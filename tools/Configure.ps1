#requires -Version 5.1
<#
.SYNOPSIS
Configure an existing DualSense for RDR2 2.2.4 installation with Speaker+ 1.6 through 1.8.
.DESCRIPTION
Close the game first. Only the PS shortcuts and touchpad bindings change by
default. TuneFeedback also sets the feedback values below, including full
speaker volume and microphone whistle detection. QuietRiding changes only the
automatic trigger pulses while riding and leaves hoof haptics alone. Restore replaces the entire
INI with DualSenseRDR2.ini.before-plus.bak. Use -WhatIf to preview either operation.
#>
[CmdletBinding(SupportsShouldProcess, DefaultParameterSetName='Apply')]
param(
    [Parameter(Mandatory)][ValidateNotNullOrEmpty()][string]$GameDir,
    [Parameter(ParameterSetName='Apply')][switch]$TuneFeedback,
    [Parameter(Mandatory,ParameterSetName='Riding')][switch]$QuietRiding,
    [Parameter(Mandatory,ParameterSetName='Restore')][switch]$Restore
)
Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'

function Assert-LocalFile([string]$Path, [switch]$Directory) {
    $attr = [IO.File]::GetAttributes($Path)
    if (($attr -band [IO.FileAttributes]::ReparsePoint) -or
        ([bool]($attr -band [IO.FileAttributes]::Directory) -ne [bool]$Directory)) {
        throw "Unexpected file type or link at $Path"
    }
}

$dir = Get-Item -LiteralPath $GameDir -Force
if ($dir -isnot [IO.DirectoryInfo] -or $dir.FullName -notmatch '^[A-Za-z]:\\.+') {
    throw 'Specify the local game directory containing RDR2.exe.'
}
$root = $dir.FullName
while ($dir) {
    Assert-LocalFile $dir.FullName -Directory
    $dir = $dir.Parent
}
$ini = Join-Path $root 'DualSenseRDR2.ini'
$backup = "$ini.before-plus.bak"
$core = Join-Path $root 'DualSenseRDR2\DualSenseCore.dll'
Assert-LocalFile (Join-Path $root 'DualSenseRDR2') -Directory
foreach ($path in @("$root\RDR2.exe", "$root\DualSenseRDR2.asi", $core, $ini)) {
    Assert-LocalFile $path
}
# Inspect version strings without loading or executing the installed DLL.
$binary = [Text.Encoding]::ASCII.GetString([IO.File]::ReadAllBytes($core))
if ($binary -notmatch '(?<![\d.])2\.2\.4\x00' -or $binary -notmatch 'Speaker\+ 1\.[678] loaded\b') {
    throw 'This tool requires the DualSense 2.2.4 core with Speaker+ 1.6 through 1.8.'
}
$hasBackup = Test-Path -LiteralPath $backup
if ($hasBackup) { Assert-LocalFile $backup }
$utf8 = [Text.UTF8Encoding]::new($false, $true)
$old = $utf8.GetString([IO.File]::ReadAllBytes($ini))
if ($Restore) {
    if (-not $hasBackup) { throw 'No original INI backup was found.' }
    $new = $utf8.GetString([IO.File]::ReadAllBytes($backup))
    $action = 'Restore the full original INI and save the current INI separately'
} else {
    $settings = [ordered]@{
        General  = [ordered]@{ PSShortcuts=1; PSHoldMs=700 }
        Touchpad = [ordered]@{
            Click='MAP'; LongPress='EAGLE_EYE'; LongPressMs=500
            SwipeLeft='JOURNAL'; SwipeRight='SATCHEL'; SwipeUp='UP'; SwipeDown='DOWN'; TwoFingerTap='KEY_F6'
        }
    }
    $action = 'Enable PS shortcuts and touchpad gestures'
    if ($QuietRiding) {
        $settings = [ordered]@{ Triggers = [ordered]@{ RidingPulse=0 } }
        $action = 'Disable automatic riding pulses on both triggers only'
    } elseif ($TuneFeedback) {
        $settings['Mic'] = [ordered]@{ WhistleForHorse=1; Sensitivity='1.6'; Cooldown=3 }
        $settings['Speaker'] = [ordered]@{ Mechanics=2; Volume=1; Ambient=1; UI=1 }
        $settings['Haptics'] = [ordered]@{
            Enabled=1; Actions='0.5'; WheelClick='0.6'; Footsteps='0.35'; Horse='0.5'; Weather='0.3'
        }
        $settings['Triggers'] = [ordered]@{ Enabled=1; RidingPulse=0; AimResistance=2 }
        $action += ', enable whistle detection, set speaker volume to 100%, disable trigger gait pulses and tune feedback'
    }
    # Keep the original UTF-8 BOM, line endings, comments and unrelated keys.
    $bom = if ($old.StartsWith([string][char]0xFEFF, [StringComparison]::Ordinal)) { 1 } else { 0 }
    $eol = if ($old.Contains("`r`n")) { "`r`n" } else { "`n" }
    $lines = [regex]::Split($old.Substring($bom), '(?<=\n)')
    $section = ''
    $headers = @{}
    $seen = @{}
    for ($i=0; $i -lt $lines.Length; $i++) {
        if ($lines[$i] -match '^\s*\[([^\]]+)\]\s*$') {
            $section = $Matches[1].Trim()
            if ($settings.Contains($section)) {
                if ($headers.ContainsKey($section)) { throw "Duplicate section [$section]." }
                $headers[$section] = $i
            }
        } elseif ($settings.Contains($section) -and
                  $lines[$i] -match '^([ \t]*(\w+)[ \t]*=[ \t]*)([^;\r\n]*?)([ \t]*(?:[;#][^\r\n]*)?\r?\n?)$') {
            $key = $Matches[2]
            if (-not $settings[$section].Contains($key)) { continue }
            if ($seen["$section.$key"]) { throw "Duplicate key [$section] $key." }
            $seen["$section.$key"] = $true
            $tail = $Matches[4]
            if ($tail.StartsWith(';') -or $tail.StartsWith('#')) { $tail = ' ' + $tail }
            $lines[$i] = $Matches[1] + $settings[$section][$key] + $tail
        }
    }
    foreach ($section in $settings.Keys) {
        if (-not $headers.ContainsKey($section)) { throw "Missing section [$section]." }
        $index = $headers[$section]
        foreach ($key in $settings[$section].Keys) {
            if ($seen["$section.$key"]) { continue }
            if (-not $lines[$index].EndsWith([char]10)) { $lines[$index] += $eol }
            $lines[$index] += "$key=$($settings[$section][$key])$eol"
        }
    }
    $new = $old.Substring(0,$bom) + ($lines -join '')
}
if ($old.Equals($new)) { Write-Output 'No changes needed.'; return }
if (-not $PSCmdlet.ShouldProcess($ini, $action)) { return }
if (Get-Process -Name RDR2,PlayRDR2,RDR2_BE -ErrorAction SilentlyContinue) {
    throw 'Close RDR2 and its launcher before changing the INI.'
}

# Replace within the same directory. Never overwrite the first backup.
$id = [Guid]::NewGuid().ToString('N')
$temp = "$ini.$id.tmp"
$save = $null
if ($Restore) { $save = "$ini.before-restore.$id.bak" }
elseif (-not $hasBackup) { $save = $backup }
$stream = [IO.File]::Open($temp, 'CreateNew', 'Write', 'None')
try {
    try {
        $bytes = $utf8.GetBytes($new)
        $stream.Write($bytes,0,$bytes.Length)
    } finally { $stream.Dispose() }
    Assert-LocalFile $ini
    if (-not $old.Equals($utf8.GetString([IO.File]::ReadAllBytes($ini)))) { throw 'INI changed. Please retry.' }
    if ($save -and (Test-Path -LiteralPath $save)) { throw 'Backup already exists. Please retry.' }
    if ($save) { [IO.File]::Replace($temp, $ini, $save) }
    else { [IO.File]::Replace($temp, $ini, [NullString]::Value) }
    if ($save) { Write-Output "Saved $save" }
    Write-Output "Updated $ini"
} finally {
    if ([IO.File]::Exists($temp)) { [IO.File]::Delete($temp) }
}
