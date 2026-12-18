param([int]$Port = 3000)
$ErrorActionPreference = 'Stop'
$server = Join-Path $PSScriptRoot 'build/racing-server.exe'
$web = Join-Path $PSScriptRoot 'web'
if (!(Test-Path $server) -or !(Test-Path "$web/racing.wasm")) { throw 'Primero ejecuta racing/build.ps1' }
& $server $Port $web
