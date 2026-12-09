# $\textbf{stm32-function-generator}$

## 1. Project Information

| Parameter | Description |
|---|---|
| Author | Maksymilian Macionczyk |
| University | AGH University of Krakow |
| Course | Microprocessor Systems II |
| Academic Year | 2026/2027 |
| Development Environment | STM32CubeIDE, STM32CubeMX|
| Hardware Platform | STM32F407 |
| Project Status | In Progress |

## 2. Project Overview

The goal of the project is a DDS function generator, featuring parameter control using a rotary encoder and display with an OLED screen.

## 3. Initial Requirements

### Functional Requirements

- **Waveform Generation (DDS)**: Real-time synthesis of standard waveforms (sine, square, triangle, sawtooth) using a phase accumulator and lookup tables (LUT). 
- **Waveform Control**: Adjustment of output frequency, amplitude, DC offset, symmetry coefficient, duty cycle etc. via rotary encoder.
- **OLED User Interface**: Display of active waveform parameters.
- **Output Signal**: Output generation via built-in DAC.

### Optional Features

- ** bbb ** 
### Technical Requirements
- **Input interfaces:**
  - Control: Quadrature rotary encoder with integrated push button
- **Output interfaces:** 
    - Built-in 12-bit DAC 
    - Display interface: SH1106 OLED display over I2C 


## 4. System Architecture

Provide a block diagram of the proposed system.

Describe the main HDL modules, their responsibilities,
and the interfaces between them.

| Module | Description |
|---|---|
| `top` | Top-level module |


## 7. References and External Resources

List all external resources used in the project:

- Documentation and datasheets
- Application notes
- Tutorials
- External HDL modules and IP cores
- Other relevant sources
