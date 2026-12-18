param([string]$Emsdk = "$env:USERPROFILE/.codex/tools/emsdk", [switch]$NativeOnly)
$ErrorActionPreference = 'Stop'
Push-Location $PSScriptRoot
try {
    New-Item -ItemType Directory -Force .deps, build | Out-Null
    if (!(Test-Path .deps/crow/include/crow.h)) {
        git clone --depth 1 --branch v1.3.3 https://github.com/CrowCpp/Crow.git .deps/crow
        if ($LASTEXITCODE) { throw 'No se pudo descargar Crow' }
    }
    if (!(Test-Path .deps/asio/asio/include/asio.hpp)) {
        git clone --depth 1 --branch asio-1-36-0 https://github.com/chriskohlhoff/asio.git .deps/asio
        if ($LASTEXITCODE) { throw 'No se pudo descargar Asio' }
    }
    & g++ -std=c++20 -O2 -DASIO_STANDALONE -I .deps/crow/include -I .deps/asio/asio/include src/server.cpp -o build/racing-server.exe -lws2_32 -lmswsock -static -pthread
    if ($LASTEXITCODE) { throw 'Fallo al compilar servidor' }
    & g++ -std=c++20 -O2 tests/core_test.cpp -o build/core-test.exe -static
    if ($LASTEXITCODE) { throw 'Fallo al compilar pruebas' }
    & ./build/core-test.exe
    if ($LASTEXITCODE) { throw 'Pruebas del nucleo fallidas' }
    if (!$NativeOnly) {
        $compiler = Join-Path $Emsdk 'upstream/emscripten/em++.exe'
        if (!(Test-Path $compiler)) { throw "Instala y activa Emscripten 6.0.10 en $Emsdk o especifica -Emsdk" }
        & $compiler src/client.cpp -std=c++20 -O2 -sMIN_WEBGL_VERSION=2 -sMAX_WEBGL_VERSION=2 -sALLOW_MEMORY_GROWTH=1 -sENVIRONMENT=web -o web/racing.js
        if ($LASTEXITCODE) { throw 'Fallo al compilar WebAssembly' }
    }
    Write-Host 'Build listo. Ejecuta: ./racing/start.ps1'
} finally { Pop-Location }
