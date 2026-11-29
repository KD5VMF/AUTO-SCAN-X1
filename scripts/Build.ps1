param(
    [Parameter(Mandatory=$true)]
    [string]$Libraries,

    [string]$Port = "",

    [switch]$Upload
)

clear
$ErrorActionPreference = "Stop"

$Root = Split-Path $PSScriptRoot -Parent
$Sketch = "$Root\firmware\AutoScanX1"
$Build = "$Root\build"

$FQBN = "esp32:esp32:waveshare_esp32_s3_touch_lcd_43B:PSRAM=enabled,PartitionScheme=app3M_fat9M_16MB,CDCOnBoot=cdc,UploadSpeed=512000"

$Libraries = (Resolve-Path $Libraries).Path

foreach ($Item in @(
    "ESP32_Display_Panel",
    "ESP32_IO_Expander",
    "esp-lib-utils",
    "lvgl",
    "lv_conf.h"
)) {
    if (!(Test-Path "$Libraries\$Item")) {
        throw "Missing manufacturer dependency: $Item"
    }
}

New-Item -ItemType Directory -Force $Build | Out-Null

arduino-cli compile `
    --fqbn $FQBN `
    --libraries $Libraries `
    --build-path $Build `
    $Sketch

if ($LASTEXITCODE -ne 0) {
    throw "Compilation failed"
}

Write-Host "Compilation: PASS" -ForegroundColor Green

if ($Upload) {

    if (!$Port) {
        throw "Specify the ESP32 serial port with -Port"
    }

    arduino-cli board list

    Write-Host "Disconnect vehicle wiring before uploading." -ForegroundColor Yellow
    Write-Host "Verify the correct ESP32 and back up its factory firmware." -ForegroundColor Yellow

    if ((Read-Host "Type FLASH to upload to $Port") -cne "FLASH") {
        throw "Upload cancelled"
    }

    arduino-cli upload `
        --fqbn $FQBN `
        --port $Port `
        --input-dir $Build `
        $Sketch

    if ($LASTEXITCODE -ne 0) {
        throw "Upload failed"
    }

    Write-Host "Upload: PASS" -ForegroundColor Green
}
