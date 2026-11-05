# FreeRTOS OLED Simulation Controller

Firmware for an STM32-based controller with an OLED menu, joystick navigation,
and PLC-style digital input/output. Each menu item is a separate simulation
program that runs while its item screen is active.

## Hardware

### MCU and connected hardware

- **MCU:** STMicroelectronics STM32F412ZGT6 (ARM Cortex-M4 with FPU).
- The `.ioc` configuration uses STM32CubeMX and STM32Cube firmware for STM32F4
  version 1.28.3.

The controller connects the MCU to an X-NUCLEO-PLC01A1 digital I/O board, an
SSD1306 OLED, a two-axis joystick, four program buttons, and an emergency-stop
button. The wiring diagram below shows the system connections.

![Controller hardware wiring diagram](./Documentation/diagrams/Full_Schematic.jpg)

### Peripherals and signal connections

| Function | MCU peripheral / pins | Notes |
| --- | --- | --- |
| Joystick X | PC0 / ADC1 channel 10 | ADC1 scans continuously with circular DMA. |
| Joystick Y | PA3 / ADC1 channel 3 | ADC1 scans continuously with circular DMA. |
| Controller button | PC3 / EXTI line 3 | Pull-up, falling-edge interrupt, and software debounce; used for menu selection and setting edits. |
| Emergency-stop button | PC5 / EXTI line 5 | Pull-up, both-edge interrupt, and software debounce; toggles the emergency-stop state. |
| Program buttons 1–4 | PF11, PF12, PF15, PG14 | Pull-up, falling-edge interrupts, and software debounce. Their functions are shown in the Runtime overview. |
| Emergency LED | PF6 / TIM10 channel 1 | PWM is off when emergency stop is inactive. When active, the LED stays at 100% for 1 second, then ramps down for 250 ms and up for 250 ms; the 1.5-second cycle repeats. |
| Onboard LEDs | LD1: PB0, LD2: PB7, LD3: PB14 | Configured as GPIO outputs; the current application does not toggle them. |
| SSD1306 OLED | I2C1: PB6 SCL, PB9 SDA | 128x64 display, address `0x3C` (shifted for STM32 HAL). |
| PLC I/O bus | SPI1: PA5 SCK, PA6 MISO, PA7 MOSI | Shared serial bus to the PLC I/O board. |
| PLC input chip select | PD15 / `SPI_CS1` | Selects the input device. |
| PLC output chip select | PD14 / `SPI_CS2` | Selects the output device. |
| PLC output enable | PE9 / `SPI_OUT_EN` | Set high by `PlcIo_Init()`. |
| Debug UART | USART3: PD8 TX, PD9 RX | 115200 baud, 8 data bits, no parity, 1 stop bit; `printf` output is routed here. |

PLC channels are numbered Input 1–8 and Output 1–8 in the firmware. Their
signal assignments for the Machine program are listed in the Runtime overview.
Check the I/O board and external wiring before connecting equipment.

## Development environment

The project is configured for development in **Visual Studio Code** with CMake
and Ninja. The workspace settings use STM32Cube tooling for CMake and clangd.
STM32CubeMX configuration is stored in
[`freertos_oled_display_test.ioc`](./freertos_oled_display_test.ioc).

Required tools:

- Visual Studio Code with the CMake Tools extension.
- CMake 3.22 or later and Ninja.
- The GNU Arm Embedded toolchain (`arm-none-eabi-gcc`, `arm-none-eabi-g++`,
  `arm-none-eabi-objcopy`, and `arm-none-eabi-size`).
- STM32CubeMX to inspect or regenerate the peripheral configuration.
- The STM32 extension for VS Code to flash and debug the MCU.

### Structure

Project-owned code is organized as follows:

```text
App/
  Inc/                 # Application and menu headers/assets
  Src/                 # Controller, menu, PLC I/O, and timing support
    programs/          # Individual simulation programs
Drivers/
  SSD1306/             # SSD1306 driver, fonts, configuration, and tests
Core/
  Inc/                 # STM32CubeMX-generated headers
  Src/                 # STM32CubeMX-generated startup/peripheral code
```

Application code and program logic live under `App/`; generated MCU setup and
RTOS task integration live under `Core/`. The SSD1306 driver is kept separate
from application code under `Drivers/SSD1306/`. STM32 HAL, CMSIS, and FreeRTOS
dependencies are included in `Drivers/` and `Middlewares/`.

## Build

### In VS Code

1. Open the repository folder in VS Code.
2. Let CMake Tools configure the `Debug` preset, or select `Debug` in the
   CMake status bar.
3. Select **Build** in the CMake status bar.

The resulting ELF is:

```text
build/Debug/freertos_oled_display_test.elf
```

### From a terminal

Run these commands from the repository root:

```sh
cmake --preset Debug
cmake --build --preset Debug
```

To build an optimized release image instead:

```sh
cmake --preset Release
cmake --build --preset Release
```

The build presets use Ninja and the repository's ARM GCC toolchain file.

## Flash and run

The firmware is programmed from VS Code using the **STM32 extension** and an
**ST-LINK** probe:

1. Connect the ST-LINK to the target's SWD connector and power the board.
2. Build the project using the CMake Tools `Debug` preset.
3. Open **Run and Debug** in VS Code and select
   **STM32Cube: Launch ST-Link GDB Server**.
4. Start debugging with the green arrow or press F5. The launch configuration
   builds the project and starts the ST-LINK GDB server using the selected
   project ELF.

The exact menu labels can differ between STM32 extension versions. Ensure it
uses the ST-LINK connected to this MCU and the just-built ELF.

## Runtime overview

- `ControllerTask` reads joystick values from ADC1 DMA and processes debounced
  button presses. The controller button selects and commits settings in the
  menu. The four program buttons follow their physical 2x2 positions (not
  numerical button order):

  Machine button commands are disabled during processing and while the machine
  is in an error state.

  **Machine**

  ```
  +-----------------+---------------------+
  | Open door       | Open workholding    |
  +-----------------+---------------------+
  | Close door      | Close workholding   |
  +-----------------+---------------------+
  ```

  **Gripper**

  ```
  +------+----------------+
  | Idle | Open gripper   |
  +------+----------------+
  | Idle | Close gripper  |
  +------+----------------+
  ```

  These buttons have no program action in menus, settings, or Test IO. The
  emergency button pauses the active program, forces PLC outputs off, and
  displays the emergency status on Machine and Gripper screens. Pressing it
  again resumes the saved program state.
- Each program declares its setting descriptors in its source file:
  `Machine_Settings`, `Gripper_Settings`, and `TestIo_Settings`. Each descriptor
  provides a display name, labeled options with integer values, and a default
  option index. Test IO defines one ON/OFF setting for each of its eight
  outputs; Gripper defines its start position, part selection, and movement
  times; Machine defines its equipment, cycle, and signal settings. A program
  can read its selected value with
  `ProgramSettings_GetValue(program_id, setting_index)`. Setting indexes are
  zero-based, and the getter returns the integer value for the selected option.
  `ProgramSettings_Init()` applies descriptor defaults at startup. Settings are
  held in RAM and reset to those defaults after a restart.
- To change a program's settings, edit its `*_Settings` array and matching
  `*_SETTING_COUNT` in `App/Inc/programs.h`. Each option's label is shown in
  the UI and its integer value is returned to program logic; `default_option`
  selects an option by zero-based index. When adding another program, declare
  its descriptor array, add it to the registry in
  `App/Src/program_settings.c`, and add a settings renderer to the dispatcher
  in `App/Src/menu.c`.
- Settings lists show up to four rows at a time with a scrollbar. Gripper and
  Test IO show `<:Back B:Edit ->:Start`; Machine shows context-specific hints
  for its main settings page and subgroups.
- `MenuTask` owns OLED rendering. The controller and active simulation program
  request display updates through `MenuQueue`; programs do not draw directly to
  the OLED.
- `PlcIoTask` periodically services the SPI-based PLC I/O and provides
  `PlcIo_ReadInput()` and `PlcIo_WriteOutput()` to program logic.
- `ProgramRunTask` is suspended while the menu is active. Entering an item
  initializes and processes that program; returning to the menu suspends it.
- Program processing should be non-blocking. The task calls the active
  program's `Process` function periodically, so use `ProgramTimer` for delays
  and timing sequences rather than blocking sleeps.
- **Machine** uses all eight PLC inputs for equipment requests, program
  selection, alarm reset, and program start, so no input is assigned to a Part
  sensor. Its current channel mapping is:

  | Input | Signal | Output | Signal |
  | --- | --- | --- | --- |
  | 1 | Door open request | 1 | Door open |
  | 2 | Door close request | 2 | Door closed |
  | 3 | Workholding open request | 3 | Workholding open |
  | 4 | Workholding close request | 4 | Workholding closed |
  | 5 | Program-select bit 1 | 5 | Processing |
  | 6 | Program-select bit 2 | 6 | Not processing |
  | 7 | Alarm reset | 7 | End signal |
  | 8 | Program start | 8 | Alarm |

  The item screen shows the machine phase, door/workholding states, and
  selected program code. The emergency-stop switch pauses Machine, turns its
  PLC outputs off, and displays an emergency-stop status. Pressing the switch
  again resumes the saved program state.
- Machine settings start with the equipment-presence options. Enabled Door and
  Workholding components expose their own setting groups; Programs and Signals
  have separate groups. Use up/down to select, `B` to open a group or edit a
  setting, left/right to choose a value, and left to return from a group. The
  main page displays `< Back  B:Sel  Start >`; a subgroup displays
  `<:Groups B:Edit`.

## Adding a simulation program

The `ProgramId_t` values, menu item and icon arrays, item-screen draw table,
settings renderer dispatch, task dispatch, and CMake source list must all
include a new program where applicable. Keep the menu item order aligned with
`ProgramId_t`, because the selected menu index is cast to it.

For example, to add a new `Conveyor` program:

1. **Add its module.** Create `App/Src/programs/conveyor.c` and implement:

   ```c
   void Conveyor_Init(void);
   void Conveyor_Process(void);
   void Conveyor_Pause(void);
   void Conveyor_Resume(void);
   ```

   `Conveyor_Init()` runs each time the item is entered. `Conveyor_Process()`
   runs periodically while the item remains active. `Conveyor_Pause()` and
   `Conveyor_Resume()` handle emergency-stop pauses. Initialize outputs to a
   known safe state as appropriate, and avoid blocking calls.

2. **Declare the program API.** Add those prototypes to
   [`App/Inc/programs.h`](./App/Inc/programs.h). If the screen needs to read
   program state, expose a getter here too; keep the state itself private to
   `conveyor.c`.

3. **Add the menu item and renderer.** `NUM_ITEMS` is derived from
   `PROGRAM_COUNT`; do not increment it independently. In
   [`App/Src/menu.c`](./App/Src/menu.c), add the item name and icon in the
   correct position, implement its screen drawing function, and add that
   function at the matching position in `item_screens`. Have the renderer read
   program state through getters. When program state changes, call
   `Menu_RequestRedraw()` so the menu task refreshes the active item screen.

4. **Add the program ID and task dispatch.** Add `PROGRAM_CONVEYOR` before
   `PROGRAM_COUNT` in [`App/Inc/program_run.h`](./App/Inc/program_run.h), in
   the same order as the menu item. Add `Conveyor_Init()`,
   `Conveyor_Process()`, `Conveyor_Pause()`, and `Conveyor_Resume()` to the
   corresponding switches in `StartProgramRunTask()` in
   [`Core/Src/freertos.c`](./Core/Src/freertos.c).

5. **Register settings if the program has them.** Add a descriptor array and
   count to `App/Src/programs/conveyor.c` and `App/Inc/programs.h`, register
   them in `App/Src/program_settings.c`, and add a renderer case in
   `Menu_DrawProgramSettingsScreen()` in `App/Src/menu.c`.

6. **Register the source with CMake.** Add
   `App/Src/programs/conveyor.c` to the
   `target_sources()` list in [`CMakeLists.txt`](./CMakeLists.txt).

7. **Build and test.** Build the Debug preset, then verify menu selection,
   entering the new screen, program processing, display updates, and returning
   to the menu. Check that the program leaves PLC outputs in an appropriate
   state when it is no longer active.

Programs can use [`App/Inc/plc_io.h`](./App/Inc/plc_io.h) to read or write
channels by number. `PlcIo_ReadInput(1)` returns Input 1 as `0` or `1`, and
`PlcIo_WriteOutput(1, state)` requests Output 1 off or on. The PLC task applies
outputs on its next processing cycle; software timing should not be treated as
a guarantee of exact physical switching time.

### Example: wait for an input, then pulse an output

This example shows a non-blocking sequence: when Input 1 turns on, wait 5
seconds, turn Output 1 on for 3 seconds, turn it off, and wait for Input 1 to
turn off before accepting another activation. The `Process()` function is
called repeatedly by `ProgramRunTask`; it never sleeps or holds up other
tasks.

```c
#include "menu.h"
#include "plc_io.h"
#include "program_timer.h"

typedef enum {
    WAIT_FOR_INPUT,
    WAIT_BEFORE_OUTPUT,
    OUTPUT_ON,
    WAIT_FOR_INPUT_RELEASE
} SequenceState_t;

static SequenceState_t sequence_state;
static ProgramTimer_t sequence_timer;

void Example_Init(void)
{
    PlcIo_WriteOutput(1, 0);
    sequence_state = WAIT_FOR_INPUT;
}

void Example_Process(void)
{
    switch (sequence_state) {
        case WAIT_FOR_INPUT:
            if (PlcIo_ReadInput(1)) {
                ProgramTimer_Start(&sequence_timer);
                sequence_state = WAIT_BEFORE_OUTPUT;
            }
            break;

        case WAIT_BEFORE_OUTPUT:
            if (ProgramTimer_Expired(&sequence_timer, 5000U)) {
                PlcIo_WriteOutput(1, 1);
                Menu_RequestRedraw();
                ProgramTimer_Start(&sequence_timer);
                sequence_state = OUTPUT_ON;
            }
            break;

        case OUTPUT_ON:
            if (ProgramTimer_Expired(&sequence_timer, 3000U)) {
                PlcIo_WriteOutput(1, 0);
                Menu_RequestRedraw();
                sequence_state = WAIT_FOR_INPUT_RELEASE;
            }
            break;

        case WAIT_FOR_INPUT_RELEASE:
            if (!PlcIo_ReadInput(1)) {
                sequence_state = WAIT_FOR_INPUT;
            }
            break;
    }
}
```

Replace `Example_Init()` and `Example_Process()` with the actual program's
function names and add a state getter/screen renderer if the OLED should show
the current sequence step. Start or restart the timer on each state transition
that begins a timed step. The interval is checked on each task iteration, and
PLC outputs are applied by the separate PLC task, so physical switching occurs
at or shortly after the requested software deadline.
