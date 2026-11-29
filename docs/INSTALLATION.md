# Installation and Firmware Build

## Requirements

- Windows PowerShell
- Arduino CLI
- Git
- Waveshare ESP32-S3-Touch-LCD-4.3B

Install ESP32 Arduino core 3.0.6.

```powershell
clear
arduino-cli config init
arduino-cli core update-index --additional-urls https://espressif.github.io/arduino-esp32/package_esp32_index.json
arduino-cli core install esp32:esp32@3.0.6 --additional-urls https://espressif.github.io/arduino-esp32/package_esp32_index.json
```

## Manufacturer libraries

Obtain the matching Arduino package from:

https://www.waveshare.com/wiki/ESP32-S3-Touch-LCD-4.3B

The development project used the manufacturer's 4.3B BOX Demo package.

Use its Arduino/libraries directory, including lv_conf.h.

Required versions:

- ESP32_Display_Panel 1.0.0
- ESP32_IO_Expander 1.0.1
- esp-lib-utils 0.1.2
- LVGL 8.4.0

Retain the original library directory structure.

## Board configuration

```text
esp32:esp32:waveshare_esp32_s3_touch_lcd_43B:PSRAM=enabled,PartitionScheme=app3M_fat9M_16MB,CDCOnBoot=cdc,UploadSpeed=512000
```

## Compile

From the repository root:

```powershell
clear
.\scripts\Build.ps1 -Libraries "C:\path\to\Arduino\libraries"
```

## Flash

Back up your original firmware before installing.

Disconnect all vehicle wiring.

Verify the ESP32 serial port with:

```powershell
clear
arduino-cli board list
```

Then run the build script with the upload option:

```powershell
clear
.\scripts\Build.ps1 -Libraries "C:\path\to\Arduino\libraries" -Port COM10 -Upload
```

Replace COM10 with the actual ESP32 port.

The script prompts before replacing firmware.

## Touchscreen

The sketch board configuration must have ESP_OPEN_TOUCH set to 1.

If required, enable the corresponding setting in the manufacturer library board configuration as well.

## Validation

Complete the bench and vehicle checklist before declaring the firmware operational.

This repository is a development pre-release.
