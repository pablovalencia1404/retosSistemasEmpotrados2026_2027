$ErrorActionPreference = 'Stop'

$rates = @(4800, 9600, 19200, 38400, 57600, 115200)
$compileScript = Join-Path $PSScriptRoot 'compilar.ps1'
$count = 0

foreach ($uart in 0..3) {
    foreach ($rate in $rates) {
        & $compileScript -Uart $uart -Baudios $rate
        $count++
    }
}

Write-Host "Correcto: compiladas $count combinaciones UART/velocidad para ARM7TDMI."
