param([ValidateSet('Debug','Release')] [string] $Configuration = 'Debug')

$ErrorActionPreference = 'Stop'
$client = Join-Path $PSScriptRoot "..\$Configuration\DnsClient.exe"

function Test-ClientOutput($OutputLines, $Expected) {
    $results = @($OutputLines | ForEach-Object {
        if ($_ -match '(Invalid name|\[\d+\] .+)$') { $Matches[1] }
    })
    if (($results -join "`n") -cne ($Expected -join "`n")) {
        throw "Unexpected output`n$($OutputLines -join "`n")"
    }
}

$batch = & $client --demo --auto
if ($LASTEXITCODE -ne 0) { throw "Automatic mode failed" }
Test-ClientOutput $batch @(
    '[1] portal.test -> 192.0.2.10'
    '[2] mail.test -> 198.51.100.10'
    '[3] unknown.test -> NameNotFound'
    '[4] timeout.test -> Timeout'
)

$manual = 'bad..test','PORTAL.Test.','stale.test','mail.test','exit' | & $client --demo
if ($LASTEXITCODE -ne 0) { throw "Manual mode failed" }
Test-ClientOutput $manual @(
    'Invalid name'
    '[1] portal.test -> 192.0.2.10'
    '[2] stale.test -> Timeout'
    '[3] mail.test -> 198.51.100.10'
)
Write-Output "$Configuration client tests passed"
