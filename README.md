# STM32_ADC_DMA_UART
STM32F411 Black Pill – Timer triggered ADC with DMA and UART output

## Board
- STM32F411 Black Pill
- Clock: 16 MHz (HSI)

## Objective
1. Generate 100 Hz timer using TIM2
2. Trigger ADC conversion on timer overflow
3. Transfer ADC data using DMA
4. Send ADC results via UART
5. Display output on serial terminal (PuTTY)

## Hardware Used
- STM32F411 Black Pill
- USB–UART Converter (CP2102 / CH340)

## UART Configuration
- USART2
- TX: PA2
- Baud rate: 115200

## ADC Configuration
- ADC1 Channel 0 (PA0)
- Trigger: TIM2 TRGO
- DMA: DMA2 Stream0

## Tools
- STM32CubeIDE
- PuTTY
- GitHub

## Notes
This project is implemented using **bare-metal CMSIS registers**, without HAL functions.

