<#
.SYNOPSIS
    Build and flash C/Arduino firmware to Seeed Studio XIAO ESP32C3 via PlatformIO.
.EXAMPLE
    .\tools\flash_c.ps1
    .\tools\flash_c.ps1 -Ota
#>
param(
    [switch]$Ota
)

$ErrorActionPreference = "Stop"
$ArduinoDir = Join-Path $PSScriptRoot "..\firmware\arduino"
$EnvName = if ($Ota) { "seeed_xiao_esp32c3_ota" } else { "seeed_xiao_esp32c3" }

pio run -d $ArduinoDir -e $EnvName -t upload
