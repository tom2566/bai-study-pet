# Compatibility entry point. Target only the test copy, never the desktop cursor.
& (Join-Path $PSScriptRoot 'windows-release.ps1') @args
