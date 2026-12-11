$ErrorActionPreference = 'Stop'
$base = Split-Path -Parent $PSScriptRoot
$ejecutable = Join-Path $env:TEMP 'caidas-calidad-enlace.exe'
& g++ -std=c++17 -Wall -Wextra -Werror (Join-Path $PSScriptRoot 'calidad_enlace_test.cpp') -o $ejecutable
if ($LASTEXITCODE -ne 0) { throw 'Fallo de compilacion de calidad de enlace' }
& $ejecutable
if ($LASTEXITCODE -ne 0) { throw 'Fallo de prueba de calidad de enlace' }
& node (Join-Path $PSScriptRoot 'web_senal_test.cjs')
if ($LASTEXITCODE -ne 0) { throw 'Fallo de prueba de los indicadores web' }
& node (Join-Path $PSScriptRoot 'web_estado_test.cjs')
if ($LASTEXITCODE -ne 0) { throw 'Fallo de prueba del JSON del servidor web' }
