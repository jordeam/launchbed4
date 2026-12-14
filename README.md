# PowerMeter Control Firmware

It is the PowerMeter firmware for two targets:

- Blackpill - STM32F411CEU6 (`MCU=F411`, 96 MHz, 25 MHz crystal)
- STM32F722RET6 (`MCU=F722`, 216 MHz, internal HSI)

## Build

```sh
make              # F411 Debug  -> build/f411-debug/launchbed4.elf
make MCU=f722     # F722 Debug  -> build/f722-debug/launchbed4.elf
```

In VSCodium: *CMake: Select Configure Preset* -> F411/F722 Debug/Release, then F7.
Use the matching *Debug F411/F722* launch configuration and *Flash F411/F722* task.

## Dependencies

CMSIS headers, cloned next to this folder (`../`):

```sh
git clone https://github.com/STMicroelectronics/cmsis-device-f4.git
git clone https://github.com/STMicroelectronics/cmsis-device-f7.git
git clone https://github.com/STMicroelectronics/cmsis_core.git
```


STM32F4xx Cube library:

```sh
git clone --recursive https://github.com/STMicroelectronics/STM32CubeF4.git
```

ARM toolchain:

```sh
wget -C https://developer.arm.com/-/media/Files/downloads/gnu/14.3.rel1/binrel/arm-gnu-toolchain-14.3.rel1-x86_64-arm-none-eabi.tar.xz
```

Verify if there is newer toolchain and test it first. It will be necessary to alter arm-gcc.cmake and possibly CMakeLists.txt.
