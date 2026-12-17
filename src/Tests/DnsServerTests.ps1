param([ValidateSet('Debug','Release')] [string] $Configuration = 'Debug')

$ErrorActionPreference = 'Stop'
$server = Join-Path $PSScriptRoot "..\$Configuration\DnsServer.exe"
$lines = & $server --demo
if ($LASTEXITCODE -ne 0) { throw "Server demo failed ($LASTEXITCODE)" }

# Očekivani redoslijed za tabele iz repozitorijuma.
$expected = @(
    'Forward [1] mail.test'
    'Forward [2] files.test'
    'Client 5003 [1] portal.test -> 192.0.2.10'
    'Forward [3] unknown.test'
    'Client 5004 [1] unknown.test -> NameNotFound'
    'Client 5002 [1] files.test -> 203.0.113.30'
    'Client 5001 [1] mail.test -> 198.51.100.10'
    'Client 5005 [2] mail.test -> 198.51.100.10'
    'Forward [4] unknown.test'
    'Client 5005 [3] unknown.test -> NameNotFound'
    'Forward [5] timeout.test'
    'Client 5006 [4] timeout.test -> Timeout'
    'Forward [6] timeout.test'
    'Client 5005 [5] timeout.test -> NameNotFound'
    'Client 5005 [6] portal.test -> 192.0.2.10'
)
$actual = @($lines | Where-Object { $_ -match '^(Forward|Client) ' })
if (($actual -join "`n") -cne ($expected -join "`n")) {
    throw "Unexpected server output. Check the default DNS tables.`n$($lines -join "`n")"
}
Write-Output "$Configuration server tests passed"
