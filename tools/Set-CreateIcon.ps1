#requires -Version 5.1
<#
.SYNOPSIS
Draw the Create button in the player's own vStar925 PS5 icon dictionary.
.DESCRIPTION
Close the game. Keep CreateKey.cs beside this script. Install the PS Buttons
Dualsense 2.0 gamepad_icons_pc.ytd in lml\DualSenseRDR2\data first. This
changes every Back prompt. Options, bindings and the menu picture are separate.
Use -WhatIf to preview. -Restore reinstates the original PS5 pack from the
adjacent gamepad_icons_pc.ytd.before-plus.bak. This backup is never replaced.
#>
[CmdletBinding(SupportsShouldProcess)]
param(
    [Parameter(Mandatory)][ValidateNotNullOrEmpty()][string]$GameDir,
    [switch]$Restore
)
Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'

function Assert-GameClosed {
    if (Get-Process -Name RDR2,PlayRDR2,RDR2_BE -ErrorAction SilentlyContinue) {
        throw 'Close RDR2 and its launcher before changing the icon pack.'
    }
}

function Assert-PlainFile([string]$Path) {
    $item = Get-Item -LiteralPath $Path -Force
    if ($item -isnot [IO.FileInfo] -or ($item.Attributes -band [IO.FileAttributes]::ReparsePoint) -or
        $item.LinkType) { throw "Expected a regular file without links at $Path" }
}

function Assert-Layout {
    $parent = [IO.DirectoryInfo]::new($folder)
    while ($parent) {
        if (-not $parent.Exists -or ($parent.Attributes -band [IO.FileAttributes]::ReparsePoint)) {
            throw "Missing directory or unexpected link at $($parent.FullName)"
        }
        $parent = $parent.Parent
    }
    Assert-PlainFile (Join-Path $root 'RDR2.exe')
    Assert-PlainFile $target
}

function Read-IconFile([string]$Path) {
    Assert-PlainFile $Path
    $stream = [IO.File]::Open($Path, 'Open', 'Read', 'Read')
    try {
        if ($stream.Length -lt 17 -or $stream.Length -gt 4MB) { throw "Unexpected icon file size at $Path" }
        $reader = [IO.BinaryReader]::new($stream)
        try { return ,$reader.ReadBytes([int]$stream.Length) }
        finally { $reader.Dispose() }
    } finally { $stream.Dispose() }
}

function Test-Backup {
    # Include hidden files, directories and dangling links in the collision check.
    return [IO.Directory]::GetFileSystemEntries($folder, [IO.Path]::GetFileName($backup)).Length -gt 0
}

function Read-Original {
    $original = Read-IconFile $backup
    if (-not [DualSensePlus.CreateKey]::IsStock($original)) { throw "Unrecognized backup at $backup" }
    return ,$original
}

Assert-GameClosed
$game = Get-Item -LiteralPath $GameDir -Force
if ($game -isnot [IO.DirectoryInfo] -or $game.FullName -notmatch '^[A-Za-z]:\\.+' -or
    [IO.DriveInfo]::new($game.Root.FullName).DriveType -eq 'Network') {
    throw 'Specify the local directory containing RDR2.exe.'
}
$root = $game.FullName
$folder = Join-Path $root 'lml\DualSenseRDR2\data'
$target = Join-Path $folder 'gamepad_icons_pc.ytd'
$backup = "$target.before-plus.bak"
Assert-Layout
$source = Join-Path $PSScriptRoot 'CreateKey.cs'
Assert-PlainFile $source
if (-not ('DualSensePlus.CreateKey' -as [type])) {
    Add-Type -TypeDefinition ([IO.File]::ReadAllText($source)) -Language CSharp
}

$current = Read-IconFile $target
$stock = [DualSensePlus.CreateKey]::IsStock($current)
if (-not $stock -and -not [DualSensePlus.CreateKey]::IsCreated($current)) {
    throw 'Expected vStar925 PlayStation Icons Replacement 2.0, PS Buttons Dualsense. Other packs are unsupported.'
}
$hasBackup = Test-Backup
if ($hasBackup) { $saved = Read-Original }
elseif ($Restore -or -not $stock) { throw "Missing original PS5 backup at $backup" }

if ($stock -eq [bool]$Restore) { Write-Output 'No changes needed.'; return }
$action = 'Draw Create on Back prompts and preserve the original PS5 icons'
if ($Restore) { $action = 'Restore the original PS5 icon dictionary' }
if (-not $PSCmdlet.ShouldProcess($target, $action)) { return }

if ($Restore) { $next = $saved }
else { $next = [DualSensePlus.CreateKey]::Build($current) }
Assert-GameClosed
Assert-Layout
$temp = "$target.$([Guid]::NewGuid().ToString('N')).tmp"
$stream = [IO.File]::Open($temp, 'CreateNew', 'Write', 'None')
try {
    try { $stream.Write($next, 0, $next.Length) }
    finally { $stream.Dispose() }
    $staged = Read-IconFile $temp
    if ($Restore) { $valid = [DualSensePlus.CreateKey]::IsStock($staged) }
    else { $valid = [DualSensePlus.CreateKey]::IsCreated($staged) }
    if (-not $valid) { throw 'Failed to verify the staged dictionary.' }

    Assert-Layout
    $latest = Read-IconFile $target
    if ($Restore) { $unchanged = [DualSensePlus.CreateKey]::IsCreated($latest) }
    else { $unchanged = [DualSensePlus.CreateKey]::IsStock($latest) }
    if (-not $unchanged) { throw 'Icon pack changed during preparation. Please retry.' }
    if (-not $hasBackup) {
        # Copy fails if another file appeared here. Never replace the first backup.
        [IO.File]::Copy($target, $backup, $false)
        Write-Output "Saved $backup"
    }
    [void](Read-Original)
    Assert-GameClosed
    Assert-Layout
    Assert-PlainFile $temp
    [IO.File]::Replace($temp, $target, [NullString]::Value)
    Write-Output "Updated $target"
} finally {
    if ([IO.File]::Exists($temp)) { [IO.File]::Delete($temp) }
}
