param([ValidateSet('Debug','Release','All')] [string] $Configuration = 'Debug')

$ErrorActionPreference = 'Stop'
$builds = if ($Configuration -eq 'All') { 'Debug','Release' } else { $Configuration }
foreach ($build in $builds) {
    Write-Output "Testing $build"
    $bin = Join-Path $PSScriptRoot "..\$build"
    foreach ($name in 'DnsTests','DnsClient','DnsServer') {
        if (!(Test-Path -LiteralPath (Join-Path $bin "$name.exe"))) {
            throw "Missing $name.exe. Build DnsSimulation.sln ($build x86) first."
        }
    }

    & (Join-Path $bin 'DnsTests.exe')
    if ($LASTEXITCODE -ne 0) { throw "$build C++ tests failed" }
    & (Join-Path $PSScriptRoot 'DnsClientTests.ps1') $build
    & (Join-Path $PSScriptRoot 'DnsServerTests.ps1') $build
    & (Join-Path $PSScriptRoot 'UdpTests.ps1') $build
    Write-Output "$build all tests passed"
}
