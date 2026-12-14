# Interview task for STM32F412 Discovery Kit on Win 11 for Developer Position @ CodeBridge

---

## Installation
#### [Install ST-LINK USB driver](https://www.st.com/en/development-tools/stsw-link009.html)

#### Clone the repository and change into the cloned directory:
   ```bash
   git clone https://github.com/ZaRdEr15/stm32f412.git
   cd stm32f412
   ```

#### Run the setup script (takes ~3 minutes):
   In **PowerShell (Admin)**, run:
   ```powershell
   Set-ExecutionPolicy -ExecutionPolicy RemoteSigned -Scope CurrentUser -Force
   .\install.ps1
   ```

#### Close and reopen the terminal for all environment variables (*PATH*) to take effect.

#### Generate the compilation database (*compile_commands.json*):
   ```powershell
   .\generate_comp_db.ps1
   ```

> [!TIP]
> If you accidentally closed the prompt to install the **clangd** language server in VS Code:
> Press *Ctrl + Shift + P*, then run **clangd: Download language server** and accept the installation.

## Usage
### Building Code
```bash
make -j $env:NUMBER_OF_PROCESSORS
```

### Cleaning Build Files
To remove compiled object files and executables:
```bash
make clean
```

### Flashing to Target Board (connect to CN6 connector via USB)
To flash the executable onto the board, run the flash script:
```powershell
.\flash.ps1
```

### Launching Serial Terminal (connect to CN6 connector via USB)
Launch a new terminal to monitor serial output and send commands (press *Enter* to send, *Backspace* to erase):
```powershell
.\monitor.ps1 # Press 'Ctrl + c' to close
```

### Controlling PWM via UART
With `.\monitor.ps1` running, send commands over UART:
- `PWM <freq_hz> <duty_pct>`: Stage frequency in Hz and duty cycle (0-100%), e.g. `PWM 20 50`.
- `PWM RESET`: Apply staged settings to **TIM2** (which controls **PA5/LD9**) and save them to QSPI flash if changed.

If the flash sector has not been written yet, the default PWM settings are **200 Hz** and **70%**.

When Discovery kit resets or repowers, PWM automatically starts with the saved settings restored from QSPI flash.

### Controlling ADC via UART
With `.\monitor.ps1` running, send commands over UART:
- `ADC START`: Starts continuous ADC reading of internal temperature sensor on **ADC1_IN18** and transmits via UART, e.g. `ADC Temp Reading: 23.6 deg C`. Saves state to QSPI flash if changed.
- `ADC STOP`: Stops the continuous ADC reading. Saves state to QSPI flash if changed.

If you start typing a new command, periodic ADC printing is temporarily paused until the command is erased or *Enter* is pressed. 

When the Discovery kit resets or repowers, continuous ADC reading automatically resumes if it was saved as active in QSPI flash.

### Controlling DAC via UART
With `.\monitor.ps1` running, send commands over UART:
- `DAC <SINE|SQUARE|TRIANGLE> <freq_hz> <period_ms>`: Starts 6-bit DAC signal generation for a specified duration, and saves settings to QSPI flash when changed. When period elapses, output stops automatically without writing to QSPI flash. 
- `DAC STOP`: Stops DAC signal generation and saves stopped state to QSPI flash.

When Discovery kit resets or repowers, saved settings are restored from QSPI flash and DAC signal automatically starts with the same waveform, frequency, and period from the beginning of the period (unless stopped or uninitialized).

> [!NOTE]
> In order to use the DAC, connect 6-bit R-2R ladder (`b0` LSB to `b5` MSB) to Arduino UNO connector pins:

| **Bit number**            | b0 | b1 | b2 | b3 | b4 | b5 |
| ------------------------- | -- | -- | -- | -- | -- | -- |
| **Arduino UNO connector** | D0 | D8 | D7 | D4 | D2 | D1 |

### Formatting Code
Highlight code you wish to format, then press **Ctrl + K, Ctrl + F**.

> [!NOTE]
> Formatting rules are defined in *.clang-format*. Learn more about formatting options in the [Clang documentation.](https://clang.llvm.org/docs/ClangFormatStyleOptions.html)

## Roadmap

### TFT & JPEG Display Task Status
Work on the third task is partially complete: 16-bit FSMC and basic 240x240 TFT rendering (*TFT_Init()*, and horizontal strip drawing) are working. The remaining steps to complete the full pipeline are:

- [x] **FSMC & basic TFT bring-up:** Configured 16-bit FSMC Bank 1 and verified backlight, reset, colors, and strip rendering on the 240x240 LCD.
- [ ] **Clock configuration for USB:** Increase `SYSCLK` (e.g., to 96 MHz) so the 48 MHz USB clock requirement is met.
- [ ] **USB mass storage & filesystem:** Enable `USB_OTG_FS` (Device only), `USB_DEVICE` Middleware with **MSC**, and **FATFS** Middleware to read image files from storage.
- [ ] **QUADSPI optimization:** Optimize QUADSPI access using quad-mode commands when storing/reading data on flash.
- [ ] **LibJPEG strip decoding:** Add **LIBJPEG** from Middleware and decode images in horizontal strips rather than buffering a full frame in SRAM.
- [ ] **Stack & memory sizing:** Review and increase stack/buffer sizes if needed once **FATFS** and **LibJPEG** are integrated.
- [ ] **DMA acceleration:** Enable DMA transfers after core functionality and any timing/bus issues are resolved.


## Debugging
1. Connect STM32F412G-DISCO board to PC via USB to CN6 connector.
2. Press **F5** to start debugging.

* Set breakpoints by clicking next to line numbers.

> [!WARNING]
> **Limit active code breakpoints to 6.** [RM0402](https://www.st.com/resource/en/reference_manual/rm0402-stm32f412-advanced-armbased-32bit-mcus-stmicroelectronics.pdf) (Section 30.12, p. 1126) notes 8 FPB hardware comparators, 6 are allocated for instruction breakpoints and 2 for literal matching/debugger overhead.

* Pause or continue code execution (*F5*), step over (*F10*), step into (*F11*), step out (*Shift+F11*), restart (*Ctrl+Shift+F5*), stop execution (*Shift+F5*) using the debug toolbar.
* Monitor local and global variables and view the call stack.
* Inspect hardware registers and bitfields under **XPeripherals** (thanks to [CMSIS System View Description file](https://github.com/cmsis-svd/cmsis-svd-data/blob/main/data/STMicro/STM32F412.svd)).
* Inspect specific registers by typing their macro definitions into the **Watch** window.
* Track real-time global or static variable changes using **Cortex Live Watch**.

> [!NOTE]
> If the execution is paused inside the debugger after stopping debugging session remember to reset the Discovery Kit to continue normal execution. 

## Source Control
Follow the [Conventional Commits format:](https://gist.github.com/qoomon/5dfcdf8eec66a051ecd85625518cfd13) `<type>: <description>`.  

Example: `feat: add LED initialization`

## Documentation & datasheets
* [CubeMX User Manual](https://dev.st.com/stm32cube-docs/stm32cubemx/6.18.0/en/docs/markup/CubeMX_UserManual/CubeMX_UserManual_toc.html)
* [Discovery kit with STM32F412ZG MCU](https://www.st.com/resource/en/user_manual/um2032-discovery-kit-with-stm32f412zg-mcu-stmicroelectronics.pdf)
* [Description of STM32F4 HAL and low-layer drivers](https://www.st.com/resource/en/user_manual/um1725-description-of-stm32f4-hal-and-lowlayer-drivers-stmicroelectronics.pdf)
* [STM32F412 advanced Arm®-based 32-bit MCUs](https://www.st.com/resource/en/reference_manual/rm0402-stm32f412-advanced-armbased-32bit-mcus-stmicroelectronics.pdf)
* [STM32F412xE STM32F412xG Datasheet](https://www.st.com/resource/en/datasheet/stm32f412ce.pdf)
* [STM32F412G-DISCO Schematic](https://www.st.com/resource/en/schematic_pack/mb1209-f412zgt6-d04_schematic.pdf)
