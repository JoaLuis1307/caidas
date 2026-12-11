$ErrorActionPreference = 'Stop'
$base = Split-Path -Parent $PSScriptRoot
$destino = Join-Path $env:TEMP 'caidas-verificar-calibracion'
New-Item -ItemType Directory -Path $destino -Force | Out-Null
Copy-Item (Join-Path $base 'firmware\Nodo_ESP32C3_Diagnostico\*.h') $destino -Force
foreach ($archivo in @('EstadoNodo.cpp', 'DetectorCaidas.cpp', 'CalibracionNodo.cpp', 'CalibracionMAX.cpp', 'MenuSerialNodo.cpp', 'PulsadoresNodo.cpp')) {
  Copy-Item (Join-Path $base "firmware\Nodo_ESP32C3_Diagnostico\$archivo") $destino -Force
}
Copy-Item (Join-Path $PSScriptRoot 'calibracion\*') $destino -Force
Push-Location $destino
try {
  foreach ($id in @(1, 2)) {
    & g++ -std=c++17 -Wall -Wextra -Werror -include Arduino.h -I. "-DNODO_ID=$id" main.cpp EstadoNodo.cpp DetectorCaidas.cpp CalibracionNodo.cpp CalibracionMAX.cpp MenuSerialNodo.cpp PulsadoresNodo.cpp -o "prueba-d$id.exe"
    if ($LASTEXITCODE -ne 0) { throw "Fallo de compilacion D$id" }
    & ".\prueba-d$id.exe"
    if ($LASTEXITCODE -ne 0) { throw "Fallo de prueba D$id" }
  }
} finally { Pop-Location }
