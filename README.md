# Air Management

STM32-based air-quality monitoring and environment control firmware for the STM32F411CEU6 platform.

## Overview

Air Management combines air-quality sensors, AI-based mold-risk detection, fall detection, environmental display, Bluetooth control, and fan control in a FreeRTOS application built with STM32CubeIDE.

## Features

- Monitors equivalent CO2 (eCO2) and particulate dust
- Measures pressure and temperature with BMP280
- Controls the fan based on measured conditions
- Displays live readings and configurable thresholds on a 240 x 240 ST7789 TFT
- Saves eCO2 and dust thresholds to flash
- Warns with a buzzer when configured limits are exceeded
- Runs mold-risk inference with an ONNX model
- Supports fall detection with an ADXL346 accelerometer
- Communicates through Bluetooth HC-06
- Uses FreeRTOS tasks to separate sensing, display, control, communication, and AI workloads

## Hardware

- MCU: STM32F411CEU6
- Display: 240 x 240 IPS TFT, ST7789
- Air-quality sensor: ENS160
- Dust sensor: ADC-based dust sensor
- Pressure/temperature sensor: BMP280
- Bluetooth: HC-06
- Accelerometer: ADXL346
- Fan: TIM1-controlled fan output
- IDE: STM32CubeIDE

## Controls

- **SET:** enter threshold configuration and save settings
- **UP/DOWN:** adjust the active threshold
- Holding **UP** or **DOWN** enables repeated adjustment

Threshold changes remain in RAM until the final SET action saves them to flash.

## Project Structure

```text
Core/
  Inc/                 Application and peripheral headers
  Src/                 Firmware implementation and FreeRTOS tasks
  Startup/             STM32 startup code
Drivers/               STM32 HAL and CMSIS drivers
Middlewares/           Embedded middleware libraries
ADXL/fall/             ADXL346 fall detection implementation
.ai/                   AI model metadata
Debug/                 Generated build artifacts
Air_Mangement2.ioc     STM32CubeMX configuration
```

## Building

1. Open `Air_Mangement2.ioc` or the project in STM32CubeIDE.
2. Import the project if it is not already open.
3. Build the **Debug** or **Release** configuration.
4. Flash the generated firmware to the STM32F411CEU6 board.

Generated artifacts from an existing build are in the `Debug/` directory.

## Development Notes

- Flash-backed configuration uses a reserved sector/page selected for the target MCU.
- The application is tuned for the STM32F411CEU6 and may require pin/peripheral updates when moved to another board.
- CubeMX peripheral and pin configuration is stored in `Air_Mangement2.ioc`.

## Wiring Diagram

The diagram below follows the pin assignments in `Air_Mangement2.ioc` and the firmware peripheral configuration.

![Air Management wiring diagram](docs/wiring-diagram.svg)

Buttons connect their GPIO inputs to GND. Use a suitable driver and external supply for the fan, power each module according to its specifications, and connect all grounds together.

## Project Images

A few photos from the `dataset/images` collection show the prototype and its live air-quality display.

<p align="center">
  <img src="dataset/images/00afba27fb997bc72288.jpg" alt="Air Management prototype with live readings on the TFT" width="260">
  <img src="dataset/images/3678467606c88696dfd9.jpg" alt="Prototype hardware and air-quality display" width="260">
  <img src="dataset/images/b82a05e84456c4089d47.jpg" alt="Air-quality readings shown on the TFT during setup" width="260">
</p>

<p align="center">
  <img src="dataset/images/2e5c3e9a7f24ff7aa635.jpg" alt="Prototype showing live readings in normal air conditions" width="260">
  <img src="dataset/images/754e377577cbf795aeda.jpg" alt="Close-up of the air-quality readings and thresholds" width="260">
  <img src="dataset/images/8b8ae362a2dc22827bcd.jpg" alt="Prototype display showing a high-dust warning" width="260">
</p>
