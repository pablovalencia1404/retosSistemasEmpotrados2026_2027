param(
  [ValidateSet(0,1,2,3)][int]$Uart=1,
  [ValidateSet(4800,9600,19200,38400,57600,115200)][int]$Baudios=9600,
  [switch]$Recepcion
)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$out = Join-Path $PSScriptRoot 'build'
$clang = (Get-Command clang.exe -ErrorAction Stop).Source
$lld = (Get-Command ld.lld.exe -ErrorAction Stop).Source
New-Item -ItemType Directory -Force -Path $out | Out-Null
Push-Location $root
try {
  & $clang --target=arm-none-eabi -mcpu=arm7tdmi -marm -g -ffreestanding -c startup.S -o "$out\startup.o"
  if ($LASTEXITCODE -ne 0) { throw 'Fallo al compilar startup.S' }
  & $clang --target=arm-none-eabi -mcpu=arm7tdmi -marm -g -std=c11 -ffreestanding -Wall -Wextra -Werror -c uart.c -o "$out\uart.o"
  if ($LASTEXITCODE -ne 0) { throw 'Fallo al compilar uart.c' }
  $fuente = if ($Recepcion) { "simulacion/prueba_rx.c" } else { "main.c" }
  & $clang --target=arm-none-eabi -mcpu=arm7tdmi -marm -g -std=c11 -ffreestanding -Wall -Wextra -Werror "-DDEMO_UART=$Uart" "-DDEMO_BAUD=$Baudios" -c $fuente -o "$out\main.o"
  if ($LASTEXITCODE -ne 0) { throw 'Fallo al compilar main.c' }
  & $lld -T linker.ld "$out\startup.o" "$out\uart.o" "$out\main.o" -o "$out\reto2.axf"
  if ($LASTEXITCODE -ne 0) { throw 'Fallo al enlazar' }
  Write-Host "Generado: $out\reto2.axf (UART$Uart, $Baudios baudios)"
} finally { Pop-Location }
