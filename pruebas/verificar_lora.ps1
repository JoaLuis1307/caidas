$ErrorActionPreference = 'Stop'
$base = Split-Path -Parent $PSScriptRoot
$fuente = Join-Path $PSScriptRoot 'lora'
$salida = Join-Path (Join-Path $env:TEMP 'opencode') 'verificar-lora'
New-Item -ItemType Directory -Path $salida -Force | Out-Null

function Preparar($nombre, $archivos, $cppReal, $principal, $idNodo=1) {
  $destino = Join-Path $salida $nombre
  New-Item -ItemType Directory -Path $destino -Force | Out-Null
  foreach ($archivo in $archivos.Keys) {
    Copy-Item (Join-Path $fuente $archivo) (Join-Path $destino $archivos[$archivo]) -Force
  }
  Copy-Item (Join-Path $fuente $principal) (Join-Path $destino $principal) -Force
  Copy-Item (Join-Path $base 'firmware\Gateway_ESP8266_Diagnostico\ProtocoloLoRa.h') $destino -Force
  $real = Split-Path -Leaf $cppReal
  Copy-Item (Join-Path $base $cppReal) (Join-Path $destino $real) -Force
  Push-Location $destino
  try {
    & g++ -std=c++17 -Wall -Wextra -Werror "-DNODO_ID=$idNodo" -include Arduino.h -I. $principal $real -o 'prueba.exe'
    if ($LASTEXITCODE -ne 0) { throw "Fallo de compilacion: $nombre" }
    & .\prueba.exe
    if ($LASTEXITCODE -ne 0) { throw "Fallo de prueba: $nombre" }
  } finally { Pop-Location }
}

Preparar 'nodo' @{
  'ArduinoNodo.h' = 'Arduino.h'; 'EstadoNodo.h' = 'EstadoNodo.h'
  'BiometriaNodo.h' = 'BiometriaNodo.h'; 'GpsNodo.h' = 'GpsNodo.h'
  'LoRaNodo.h' = 'LoRaNodo.h'
  'esp_random.h' = 'esp_random.h'
} 'firmware\Nodo_ESP32C3_Diagnostico\LoRaNodo.cpp' 'main_nodo.cpp'

Preparar 'nodo-d2' @{
  'ArduinoNodo.h' = 'Arduino.h'; 'EstadoNodo.h' = 'EstadoNodo.h'
  'BiometriaNodo.h' = 'BiometriaNodo.h'; 'GpsNodo.h' = 'GpsNodo.h'
  'LoRaNodo.h' = 'LoRaNodo.h'; 'esp_random.h' = 'esp_random.h'
} 'firmware\Nodo_ESP32C3_Diagnostico\LoRaNodo.cpp' 'main_nodo.cpp' 2

Preparar 'gateway' @{
  'ArduinoGateway.h' = 'Arduino.h'; 'ConfigGateway.h' = 'ConfigGateway.h'
  'EstadoGateway.h' = 'EstadoGateway.h'; 'RecepcionGateway.h' = 'RecepcionGateway.h'
  'LoRaGateway.h' = 'LoRaGateway.h'; 'SoftwareSerial.h' = 'SoftwareSerial.h'
} 'firmware\Gateway_ESP8266_Diagnostico\LoRaGateway.cpp' 'main_gateway.cpp'

Write-Host 'OK: enlace LoRa configurado con modulos a 9600 y a 115200'
