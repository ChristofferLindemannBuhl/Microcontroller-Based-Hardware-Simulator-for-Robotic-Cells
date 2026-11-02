# FreeRTOS OLED Simulation Controller

Firmware for an STM32-based controller with an OLED menu, joystick navigation,
and PLC-style digital input/output. Each menu item is a separate simulation
program that runs while its item screen is active.

## Hardware

### MCU and development setup

- **MCU:** STMicroelectronics STM32F412ZGT6 (ARM Cortex-M4 with FPU).
- The repository does not identify the exact development-board product name.
- The `.ioc` configuration uses STM32CubeMX and STM32Cube firmware for STM32F4
  version 1.28.3.
- Programming/debugging requires a compatible SWD probe (for example, an
  ST-LINK) connected to the target. Confirm the board's power and debug
  connections before programming.

### Peripherals and signal connections

| Function | MCU peripheral / pins | Notes |
| --- | --- | --- |
| Joystick X | PC0 / ADC1 channel 10 | Read by ADC1 with circular DMA. |
| Joystick Y | PA3 / ADC1 channel 3 | Read by ADC1 with circular DMA. |
| Controller button | PC3 / EXTI line 3 | Pull-up, falling-edge interrupt with debounce; each press toggles LD3. |
| Emergency button | PC5 / EXTI line 5 | Pull-up, both-edge interrupt; each debounced press toggles the emergency stop. Active state pauses the current program and forces PLC outputs off; reset resumes the saved program state. |
| Emergency LED | PF6 / TIM10 channel 1 | PWM output is off at startup and while emergency stop is inactive. During an emergency stop, brightness ramps from 0% to 100% in 1 second and back down in 1 second. |
| User buttons 1–4 | PF11, PF12, PF15, PG14 / EXTI lines 11, 12, 15, 14 | Pull-up, falling-edge interrupts with debounce; each press toggles LD1. |
| Onboard LEDs | LD1 (green), LD2 (blue), LD3 (red) | LD1 toggles from user buttons 1–4; LD3 toggles from the controller button. |
| SSD1306 OLED | I2C2: PF0 SDA, PF1 SCL | Configured for a 128x64 display at address `0x3C` (shifted for STM32 HAL). |
| PLC I/O SPI bus | SPI1: PA5 SCK, PA6 MISO, PA7 MOSI | Shared serial bus for the PLC I/O devices. |
| PLC input chip select | PD15 / `SPI_CS1` | Used by the PLC input read. |
| PLC output chip select | PD14 / `SPI_CS2` | Used by the PLC output write. |
| PLC output enable | PE9 / `SPI_OUT_EN` | Set high by `PlcIo_Init()`. |
| Debug UART | USART3: PD8 TX, PD9 RX | Configured for 115200 baud, 8 data bits, no parity, 1 stop bit. `printf` output is routed to this UART. |

The firmware calls the PLC channels Input 1–8 and Output 1–8. Check the wiring
and PLC I/O hardware documentation to confirm which physical terminals map to
each channel before connecting equipment.

Other peripherals, including USB OTG FS, are initialized by the generated
project configuration but are not required for the menu/program flow described
below.

## Development environment

The project is configured for development in **Visual Studio Code** with CMake
and Ninja. The workspace settings use STM32Cube tooling for CMake and clangd.
STM32CubeMX configuration is stored in
[`freertos_oled_display_test.ioc`](./freertos_oled_display_test.ioc).

Required tools:

- Visual Studio Code with the CMake Tools extension (or equivalent CMake
  command-line support).
- CMake 3.22 or later.
- Ninja.
- The GNU Arm Embedded toolchain (`arm-none-eabi-gcc`, `arm-none-eabi-g++`,
  `arm-none-eabi-objcopy`, and `arm-none-eabi-size`).
- STM32CubeMX to inspect or regenerate the peripheral configuration.
- STM32 extension for VS Code to program the MCU.

The toolchain file is [`cmake/gcc-arm-none-eabi.cmake`](./cmake/gcc-arm-none-eabi.cmake).
The project vendors its STM32 HAL, CMSIS, and FreeRTOS sources in `Drivers/`
and `Middlewares/`. The SSD1306 display driver is organized separately in
[`Drivers/SSD1306`](./Drivers/SSD1306).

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

## Build

### In VS Code

1. Open the repository folder in VS Code.
2. Let CMake Tools configure the `Debug` preset, or select the `Debug` configure
   preset from the CMake status bar.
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
3. In the STM32 extension, select/configure the connected target and ST-LINK
   probe if prompted.
4. Use the extension's flash, download, or debug action to program the built
   firmware. If it asks for an image, select
   `build/Debug/freertos_oled_display_test.elf`.
5. Reset or run the target from the extension.

The exact menu labels can differ between STM32 extension versions. Ensure it
uses the ST-LINK connected to this MCU and the just-built ELF.

## Runtime overview

- `ControllerTask` reads joystick values from ADC1 DMA and processes debounced
  button presses. The controller button selects and commits settings in the
  menu. In Machine, buttons 1/2 open/close the door and buttons 3/4
  open/close the workholding; in Gripper, buttons 1 and 2 open and close the
  gripper. The
  buttons have no program action in menus, settings, or Test IO. The emergency
  button pauses the active program, forces PLC outputs off, and displays the
  emergency status on Machine and Gripper screens. Pressing it again resumes
  the saved program state.
- Each program declares its own setting descriptors in its source file
  (`Gripper_Settings` in `App/Src/programs/gripper.c`; the Door and Camera
  examples are `DoorTemplate_Settings` and `CameraTemplate_Settings`). The
  Machine program has its own descriptors in `App/Src/programs/machine.c`.
  Each descriptor provides a display name, an explicit list of
  labeled values, and a default option index. The three I/O templates define
  Settings 1–5 as ON/OFF and Settings 6–7 as 0/10/20/30; Machine defines named
  equipment and cycle settings. A program can
  read its committed value with
  `ProgramSettings_GetValue(program_id, setting_index)`; setting indexes are
  zero-based, and the getter returns the integer configured in that option.
  `ProgramSettings_Init()` applies the descriptor defaults at boot.
- To change a program's settings, edit its `*_Settings` array and matching
  `*_SETTING_COUNT` in `App/Inc/programs.h`. Each option's label is shown in
  the UI and its integer value is returned to program logic; `default_option`
  selects an option by zero-based index. When adding another program, declare
  its descriptor array and add it to the program-settings registry in
  `App/Src/program_settings.c`.
- The settings screen shows four rows at a time, with a scrollbar and a footer
  divider/control hint (`<-- Back : Confirm -->`).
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
- **Machine** follows the robot-commanded I/O mapping in `machine_definition.md`.
  The optional Part sensor setting is omitted because the specified mapping
  assigns all eight PLC inputs to other signals. Its item screen shows the
  machine phase, door/workholding movement state, and selected program code.
  The emergency-stop switch pauses the Machine program, de-energizes its PLC
  outputs, and shows an emergency-stop status. Pressing the switch again
  resumes the saved program state. Fault-injection controls are not currently
  exposed.
- Machine settings start with the equipment-presence options. Enabled Door and
  Workholding components expose their own setting groups; Programs and Signals
  have separate groups. Use up/down to select, `B` to open a group or edit a
  setting, left/right to choose a value, and left to return from a group.

## Adding a simulation program

The menu order, `ProgramId_t` values, item-screen draw table, task dispatch, and
CMake source list must all include a new program. Keep their ordering aligned:
the selected menu index is cast to `ProgramId_t`.

For example, to add a new `Conveyor` program:

1. **Add its module.** Create `App/Src/programs/conveyor.c` and implement:

   ```c
   void Conveyor_Init(void);
   void Conveyor_Process(void);
   ```

   `Conveyor_Init()` runs each time the item is entered. `Conveyor_Process()`
   runs periodically while the item remains active. Initialize outputs to a
   known safe state as appropriate, and avoid blocking calls.

2. **Declare the program API.** Add those prototypes to
   [`App/Inc/programs.h`](./App/Inc/programs.h). If the screen needs to read
   program state, expose a getter here too; keep the state itself private to
   `conveyor.c`.

3. **Add the menu item and renderer.** In [`App/Inc/menu.h`](./App/Inc/menu.h),
   increase `NUM_ITEMS`. In [`App/Src/menu.c`](./App/Src/menu.c), add the item
   name and icon in the correct
   position, implement its screen drawing function, and add that function at the
   matching position in `item_screens`. Have the renderer read program state
   through getters. When program state changes, call `Menu_RequestRedraw()` so
   the menu task refreshes the active item screen.

4. **Add the program ID and task dispatch.** Add `PROGRAM_CONVEYOR` at the
   matching position in [`App/Inc/program_run.h`](./App/Inc/program_run.h).
   Add calls to `Conveyor_Init()` and `Conveyor_Process()` in the corresponding
   switches in `StartProgramRunTask()` in
   [`Core/Src/freertos.c`](./Core/Src/freertos.c). Keep the ID order aligned
   with the menu item order.

5. **Register the source with CMake.** Add
   `App/Src/programs/conveyor.c` to the
   `target_sources()` list in [`CMakeLists.txt`](./CMakeLists.txt).

6. **Build and test.** Build the Debug preset, then verify menu selection,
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
