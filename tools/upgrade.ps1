# Upload a compiled BESA firmware to the ONE ESP32-S3 on USB, without erasing NVS
# (name / IP / Wi-Fi survive). Looks the board up by MAC in lamp_configs first, then
# checks name and IP with STATUS afterwards.
#
# usage: powershell -File upgrade.ps1 -BuildDir <arduino-cli build folder>
#   build first:  arduino-cli compile --fqbn <FQBN> --build-path <BuildDir> <BESA_LAMP_S3 folder>
param(
    [Parameter(Mandatory = $true)][string]$BuildDir,
    [string]$Cli = 'C:\Program Files\Arduino IDE\resources\app\lib\backend\resources\arduino-cli.exe',
    [string]$MySql = 'C:\Program Files\MariaDB 13.0\bin\mysql.exe',
    [string]$DbArgs = '--host=127.0.0.1 --user=root --password=1234 rcs_vesa_db'
)
$ErrorActionPreference = 'Stop'
$sketch = Split-Path $PSScriptRoot -Parent
$fqbn = 'esp32:esp32:esp32s3:CDCOnBoot=cdc,FlashSize=16M,PartitionScheme=app3M_fat9M_16MB'

$dev = @(Get-CimInstance Win32_PnPEntity | Where-Object { $_.DeviceID -match 'VID_303A&PID_1001' })
$macs = @($dev | Where-Object { $_.DeviceID -match 'PID_1001\\([0-9A-F:]{17})$' } | ForEach-Object { $Matches[1] })
$ports = @($dev | Where-Object { $_.Name -match '\((COM\d+)\)' } | ForEach-Object { $Matches[1] })
if ($macs.Count -ne 1 -or $ports.Count -ne 1) { throw "expected exactly one board on USB, found macs=$($macs -join ',') ports=$($ports -join ',') -- reseat the USB-C cable" }
$mac = $macs[0]; $port = $ports[0]

$row = & $MySql ($DbArgs -split ' ') -N --execute="SELECT board_name, ip_address FROM lamp_configs WHERE mac_address='$mac';"
if (-not $row) { throw "MAC $mac is not in lamp_configs; not uploading" }
$name, $ip = ($row -split "`t")
"board: $name  ip: $ip  mac: $mac  port: $port"

& $Cli upload -p $port --fqbn $fqbn --input-dir $BuildDir $sketch 2>&1 |
    Select-String 'Wrote 1|verified|rror' | Select-Object -Last 2 | ForEach-Object { $_.Line }
if ($LASTEXITCODE -ne 0) { throw "upload failed" }

$status = python "$PSScriptRoot\peek.py" $port STATUS 2>&1 | Select-String '^STATUS name=' | Select-Object -Last 1
"$status"
if ("$status" -match "name=$name .*wifi=$([regex]::Escape($ip)) ") { "OK: $name kept its name and IP" } else { "!! STATUS does not match $name / $ip" }
