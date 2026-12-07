# Tries a copy of a real preferences folder: every file is loaded, written to a second folder and compared with the copy.
# The original folder is only read. Both copies are deleted at the end (they can hold sign-in data). Only file names,
# states and sizes are printed, never contents.
#   tools/check_saves.ps1 [-Folder <preferences folder>] [-Keep]
param([string]$Folder = "$env:APPDATA\GuyFights\Recode-Development", [switch]$Keep)
. "$PSScriptRoot/env.ps1"
if (-not (Test-Path $Folder)) { throw "No folder $Folder" }
$work = Join-Path $Root 'build/saves'
Remove-Item $work -Recurse -Force -ErrorAction SilentlyContinue
$copy = Join-Path $work 'copy'
$written = Join-Path $work 'written'
New-Item -ItemType Directory -Force $copy, $written | Out-Null
$before = Get-ChildItem $Folder -File -Recurse | Get-FileHash | ForEach-Object { "$($_.Hash) $($_.Path)" }
# Only the game's own files: not downloaded programs, converted music or installed mods.
Get-ChildItem $Folder -File | Copy-Item -Destination $copy
if (Test-Path (Join-Path $Folder 'layouts')) { Copy-Item (Join-Path $Folder 'layouts') $copy -Recurse }
try {
    & $env:GF_GODOT --headless --path $Root --script res://tests/check_saves.gd -- "--from=$($copy -replace '\\','/')" "--to=$($written -replace '\\','/')" 2>&1
    if ($LASTEXITCODE -ne 0) { throw 'The save check failed.' }
} finally {
    $after = Get-ChildItem $Folder -File -Recurse | Get-FileHash | ForEach-Object { "$($_.Hash) $($_.Path)" }
    if (Compare-Object $before $after) { Write-Warning 'The original folder changed while the check ran (is the game open?).' } else { Write-Host 'The original folder is unchanged.' }
    if (-not $Keep) { Remove-Item $work -Recurse -Force -ErrorAction SilentlyContinue; Write-Host 'The copies were deleted.' }
}
