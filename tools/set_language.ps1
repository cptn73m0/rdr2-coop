# Sets/updates the `language` key in rdr2-coop.ini (v23 i18n).
#
# Encoding note: we write strictly UTF-8 WITHOUT BOM via .NET.
# Do NOT use `Set-Content -Encoding UTF8` (adds BOM / corrupts the INI).
#
# Examples:
#   powershell -ExecutionPolicy Bypass -File tools\set_language.ps1 -Language ru
#   powershell -ExecutionPolicy Bypass -File tools\set_language.ps1 -Language zh -Paths "D:\game\scripts\rdr2-coop.ini"
#
# This script is intentionally ASCII-only: Windows PowerShell 5.1 reads
# BOM-less .ps1 files as ANSI, so non-ASCII text here would break parsing.

[CmdletBinding()]
param(
    [ValidateSet('en', 'ru', 'zh')]
    [string]$Language = 'ru',

    # Default: every known game install.
    [string[]]$Paths = @(
        'E:\Games\Red Dead Redemption 2\scripts\rdr2-coop.ini',
        'E:\RDR2\Red Dead Redemption 2\scripts\rdr2-coop.ini',
        '\\ARINA\Red Dead Redemption 2\scripts\rdr2-coop.ini'
    )
)

$ErrorActionPreference = 'Stop'
$utf8NoBom = New-Object System.Text.UTF8Encoding($false)
$changed = 0
$skipped = 0

foreach ($path in $Paths) {
    if (-not (Test-Path -LiteralPath $path)) {
        Write-Host ('[skip] missing: {0}' -f $path)
        $skipped++
        continue
    }

    $text = [System.IO.File]::ReadAllText($path, [System.Text.Encoding]::UTF8)
    $line = 'language = ' + $Language

    if ($text -match '(?m)^\s*language\s*=') {
        $new = [regex]::Replace($text, '(?m)^\s*language\s*=.*$', $line, 1)
        $action = 'replaced'
    }
    else {
        $m = [regex]::Match($text, '(?m)^\s*player_name\s*=.*$')
        if ($m.Success) {
            $new = $text.Insert($m.Index + $m.Length, "`n$line")
        }
        else {
            $new = $text.TrimEnd() + "`n`n$line`n"
        }
        $action = 'inserted'
    }

    if ($new -ne $text) {
        [System.IO.File]::WriteAllText($path, $new, $utf8NoBom)
        $changed++
        Write-Host ('[ok] {0}: {1} -> {2}' -f $action, $path, $line)
    }
    else {
        Write-Host ('[ok] already set: {0}' -f $path)
    }
}

Write-Host ('Done: changed {0}, skipped {1} (language {2})' -f $changed, $skipped, $Language)
