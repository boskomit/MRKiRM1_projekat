param([ValidateSet('Debug','Release')] [string] $Configuration = 'Debug')

$ErrorActionPreference = 'Stop'
$bin = Join-Path $PSScriptRoot "..\$Configuration"
$processes = @()
$logs = @{}

function Start-DnsProcess($name, $arguments) {
    $info = [System.Diagnostics.ProcessStartInfo]::new()
    $info.FileName = (Resolve-Path (Join-Path $bin "$name.exe")).Path
    $info.Arguments = $arguments
    $info.UseShellExecute = $false
    $info.CreateNoWindow = $true
    $info.RedirectStandardInput = $true
    $info.RedirectStandardOutput = $true
    $info.RedirectStandardError = $true
    $process = [System.Diagnostics.Process]::Start($info)
    $script:processes += $process
    if ($name -eq 'DnsClient') {
        $logs[$process.Id] = $process.StandardOutput.ReadToEndAsync()
    }
    return $process
}

function Start-DnsServer($role) {
    $server = Start-DnsProcess DnsServer $role
    do {
        $read = $server.StandardOutput.ReadLineAsync()
        if (!$read.Wait(5000)) { throw "$role startup timed out" }
        if ($null -eq $read.Result) { throw "$role failed: $($server.StandardError.ReadToEnd())" }
    } until ($read.Result -like 'Serving UDP*')
    # Odmah prazni cijev da veći broj ispisa ne zaustavi server.
    $logs[$server.Id] = $server.StandardOutput.ReadToEndAsync()
    return $server
}

function Read-DnsOutput($process) {
    if (!$process.WaitForExit(9000)) { throw "Process $($process.Id) timed out" }
    $errors = $process.StandardError.ReadToEnd()
    if ($process.ExitCode -ne 0 -or $errors) { throw "Exit $($process.ExitCode) $errors" }
    return $logs[$process.Id].GetAwaiter().GetResult()
}

function Assert-DnsOutput($text, $expected) {
    if (!$text.Contains($expected)) { throw "Expected '$expected' in $text" }
}

function Test-DnsPackets {
    # Poslije neispravnih datagrama mora stići samo odgovor na ispravan upit.
    $socket = [Net.Sockets.UdpClient]::new()
    try {
        $socket.Connect('127.0.0.1', 5300)
        $socket.Client.ReceiveTimeout = 1500
        [byte[]]$header = 68,83,1,0,1,2,3,4,0,0,0,0
        [byte[]]$query = $header + [Text.Encoding]::ASCII.GetBytes('portal.test')
        [byte[]]$badName = $header + [Text.Encoding]::ASCII.GetBytes('bad..test')
        [byte[]]$badVersion = $query.Clone()
        $badVersion[2] = 2
        [byte[]]$oversize = $header + (,[byte]97 * 254)
        foreach ($packet in @($header, $badName, $badVersion, $oversize, $query)) {
            [void]$socket.Send($packet, $packet.Length)
        }
        $source = [Net.IPEndPoint]::new([Net.IPAddress]::Any, 0)
        $reply = $socket.Receive([ref]$source)
        $query[3] = 1
        $query[8] = 192
        $query[10] = 2
        $query[11] = 10
        if (($reply -join ',') -ne ($query -join ',')) { throw 'Unexpected packet format' }
    }
    finally { $socket.Dispose() }
}

function Test-DnsClients {
    $clients = @(1..12 | ForEach-Object { Start-DnsProcess DnsClient '' })
    foreach ($client in $clients) {
        $client.StandardInput.WriteLine("missing$($client.Id).test")
        $client.StandardInput.WriteLine('portal.test')
        $client.StandardInput.WriteLine('exit')
    }
    foreach ($client in $clients) {
        $result = Read-DnsOutput $client
        Assert-DnsOutput $result "[1] missing$($client.Id).test -> NameNotFound"
        Assert-DnsOutput $result '[2] portal.test -> 192.0.2.10'
    }
    Write-Output '12 concurrent clients passed'
}

function Test-DnsCapacity {
    # Kontrolisani korijen zadržava odgovore dok se tabela ne popuni.
    $ip = [Net.IPAddress]::Loopback
    $rootSocket = [Net.Sockets.UdpClient]::new([Net.IPEndPoint]::new($ip, 5400))
    $clientSocket = [Net.Sockets.UdpClient]::new()
    try {
        foreach ($socket in $rootSocket,$clientSocket) {
            $socket.Connect($ip, 5300)
            $socket.Client.ReceiveTimeout = 1500
        }
        $source = [Net.IPEndPoint]::new([Net.IPAddress]::Any, 0)
        $requests = @{}
        [byte[]]$query = (68,83,1,0,0,0,0,0,0,0,0,0) + [Text.Encoding]::ASCII.GetBytes('capacity.test')
        for ($id = 1; $id -le 128; $id++) {
            $query[7] = $id
            [void]$clientSocket.Send($query, $query.Length)
            $requests[$id] = $rootSocket.Receive([ref]$source)
        }
        $query[7] = 129
        [void]$clientSocket.Send($query, $query.Length)
        $busy = $clientSocket.Receive([ref]$source)
        if ($busy[3] -ne 3 -or $busy[7] -ne 129) { throw 'Unexpected overflow result' }
        for ($id = 128; $id -ge 1; $id--) {
            $response = $requests[$id]
            $response[3] = 2
            [void]$rootSocket.Send($response, $response.Length)
            $answer = $clientSocket.Receive([ref]$source)
            $query[7] = $id
            $query[3] = 2
            if (($answer -join ',') -ne ($query -join ',')) { throw "Mismatched request $id" }
        }
        # Ponovo popuni tabelu, pa provjeri isticanje svih vremenskih kontrola.
        $query[3] = 0
        $waiting = @{}
        for ($id = 1; $id -le 128; $id++) {
            $query[7] = $id
            [void]$clientSocket.Send($query, $query.Length)
            [void]$rootSocket.Receive([ref]$source)
            $waiting[$id] = $true
        }
        $clientSocket.Client.ReceiveTimeout = 3500
        while ($waiting.Count) {
            $answer = $clientSocket.Receive([ref]$source)
            $id = [int]$answer[7]
            if ($answer[3] -ne 3 -or !$waiting.ContainsKey($id)) { throw 'Timeout cleanup failed' }
            $waiting.Remove($id)
        }
        Write-Output '128 pending requests, overflow, reverse order and recovery passed'
    }
    finally {
        $clientSocket.Dispose()
        $rootSocket.Dispose()
    }
}

try {
    $root = Start-DnsServer root
    $local = Start-DnsServer local
    Test-DnsPackets
    $longName = (('a' * 63 + '.') * 3) + ('b' * 61)
    $boundary = Read-DnsOutput (Start-DnsProcess DnsClient "--auto $longName ${longName}b")
    Assert-DnsOutput $boundary "[1] $longName -> NameNotFound"
    Assert-DnsOutput $boundary 'Invalid name'
    $one = Start-DnsProcess DnsClient '--auto mail.test portal.test'
    $two = Start-DnsProcess DnsClient '--auto files.test unknown.test'
    $three = Start-DnsProcess DnsClient '--auto LAB.TEST. mail.test'
    $first = Read-DnsOutput $one
    $second = Read-DnsOutput $two
    $third = Read-DnsOutput $three
    Assert-DnsOutput $first '[1] mail.test -> 198.51.100.10'
    Assert-DnsOutput $first '[2] portal.test -> 192.0.2.10'
    Assert-DnsOutput $second '[1] files.test -> 203.0.113.30'
    Assert-DnsOutput $second '[2] unknown.test -> NameNotFound'
    Assert-DnsOutput $third '[1] lab.test -> 192.0.2.20'
    Assert-DnsOutput $third '[2] mail.test -> 198.51.100.10'
    $ports = @($first,$second,$third | ForEach-Object { ($_ -split '\r?\n')[0] } | Sort-Object -Unique)
    if ($ports.Count -ne 3) { throw "Expected three client ports" }

    Test-DnsClients
    $root.StandardInput.WriteLine('exit')
    $rootLog = Read-DnsOutput $root
    if ($rootLog.Contains('portal.test') -or $rootLog.Contains('lab.test')) {
        throw 'Local names were forwarded'
    }
    Test-DnsCapacity
    $manual = Start-DnsProcess DnsClient ''
    foreach ($line in 'mail.test','www.example.test','portal.test','exit') {
        $manual.StandardInput.WriteLine($line)
    }
    $answers = Read-DnsOutput $manual
    Assert-DnsOutput $answers '[1] mail.test -> 198.51.100.10'
    Assert-DnsOutput $answers '[2] www.example.test -> Timeout'
    Assert-DnsOutput $answers '[3] portal.test -> 192.0.2.10'
    $local.StandardInput.WriteLine('exit')
    $localLog = Read-DnsOutput $local
    Assert-DnsOutput $localLog 'Cached mail.test'
    $restarted = Start-DnsServer local
    $afterRestart = Read-DnsOutput (Start-DnsProcess DnsClient '--auto mail.test')
    Assert-DnsOutput $afterRestart '[1] mail.test -> Timeout'
    $restarted.StandardInput.WriteLine('exit')
    Assert-DnsOutput (Read-DnsOutput $restarted) 'To root [1] mail.test'
    $offline = Read-DnsOutput (Start-DnsProcess DnsClient '--auto portal.test')
    Assert-DnsOutput $offline '[1] portal.test -> Timeout'
    Write-Output "$Configuration UDP tests passed ($($ports -join ', '))"
}
finally {
    foreach ($process in $processes) {
        if (!$process.HasExited) {
            $process.StandardInput.Close()
            if (!$process.WaitForExit(1500)) { $process.Kill() }
        }
        $process.Dispose()
    }
}
