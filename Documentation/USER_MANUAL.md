# User Manual

## 1. About this product

This controller uses an STM32 board, an OLED, a two-axis joystick, four
program buttons, an emergency-stop switch, and an X-NUCLEO-PLC01A1 digital
I/O board. The current firmware provides three selectable programs:

- **Machine** — a timed machine-cycle and door/workholding simulation.
- **Gripper** — a timed gripper simulation.
- **Test IO** — a manual view of the eight digital inputs and configurable
  states for the eight outputs.

The display is 128 × 64 pixels. Settings are held in RAM and return to their
firmware defaults after a power cycle.


## 2. Controls

### Joystick and center button
There are 3 main screens, Menu, Settings and Program screen.

| Control | Menu | Settings | Program screen |
| --- | --- | --- | --- |
| Up / down | Select a program | Select a setting or row | No action |
| Right | Open the selected program's settings | Start the program; while editing, move to the next option | No action |
| Left | No action | Return to the program list; while editing, move to the previous option | Stop the program and return to its settings |
| Press joystick (center button) | Open the selected program's settings | Enter editing or save the selected option; on the Machine overview, open a settings group | No action |

After moving an axis, return the joystick to its center dead zone before
another movement on that axis will be accepted. Settings changes are only
committed when you press the center button; moving left or right while editing
shows a draft choice.

The bottom of each settings screen shows the available navigation hints. A
highlighted outline indicates the selected row; a filled highlight indicates
that the row is being edited. Lists may show only a few rows at once; use the
scrollbar at the right edge to see your position in the list.

### Four program buttons

The four buttons have program-specific actions. Their actions are available
only while the corresponding program screen is active; they do not control
settings or Test IO.

**Machine**


  ```
  +-----------------+---------------------+
  | Open door       | Open workholding    |
  +-----------------+---------------------+
  | Close door      | Close workholding   |
  +-----------------+---------------------+
  ```


The Machine buttons control the door and workholding only when the Machine
program is not processing and is not in an error state. The Machine also
accepts corresponding requests on PLC Inputs 1–4.

**Gripper**

  ```
  +------+----------------+
  | Idle | Open gripper   |
  +------+----------------+
  | Idle | Close gripper  |
  +------+----------------+
  ```

### Emergency-stop switch and indicator

Pressing the emergency-stop switch toggles the software emergency-stop state.
While active, the current program pauses and its PLC outputs are requested
off. Press the switch again to resume the paused program. The emergency LED
indicates the active state.

Treat this as a software pause only, not as a safety-rated or hardwired
emergency stop.

## 3. Starting and navigating

1. Make sure the controller and connected I/O hardware are correctly wired
   and powered.
2. On startup, the OLED shows the program list. Use up/down to select
   **Machine**, **Gripper**, or **Test IO**.
3. Press the joystick or move right to open that program's settings.
4. Review the settings before starting. Change a setting by selecting it,
   pressing the joystick, choosing an option with left/right, and pressing the
   joystick again to save it.
5. On a regular settings screen, move right to start the program. On the
   Machine settings overview, first open a group if needed; move left to return
   from a group, then move right from the overview to start Machine.
6. To return to settings, move left from the program screen. This stops or
   suspends the program as described below.

## 4. Programs

### Machine

Machine simulates a cycle using PLC input requests and configurable timing.
The item screen shows the selected program code, cycle status, and the
simulated door and workholding positions. Typical status messages include
**Idle**, **Starting**, **Processing**, **Finished**, and an error message.

#### PLC channel assignments

| Channel | Input signal | Output signal |
| --- | --- | --- |
| 1 | Door open request | Door open status |
| 2 | Door close request | Door closed status |
| 3 | Workholding open request | Workholding open status |
| 4 | Workholding close request | Workholding closed status |
| 5 | Program-select bit 1 | Processing |
| 6 | Program-select bit 2 | Not processing |
| 7 | Alarm reset | End signal |
| 8 | Program start | Alarm |

Inputs 5 and 6 form a two-bit program code: both inactive is code 0, Input 5
alone is code 1, Input 6 alone is code 2, and both active is code 3. Code 0
does not start a cycle. The program code is shown on the Machine screen.

With **Start mode** set to **Signal**, a cycle starts on a rising request at
Input 8 when the selected program code is nonzero. Release Input 8 before
another cycle can be armed. With **Start mode** set to **Program**, selecting
a nonzero program code starts cycles automatically; after each cycle and the
configured completion wait, another cycle can start while the code remains
nonzero. Set the code to 0 to prevent another cycle from starting.

Before a cycle starts, enabled door and workholding equipment must be in the
simulated closed position. If the cycle starts with either enabled device
open or moving, Machine enters an error state. Opening an enabled device
during processing also causes an error. Correct the condition, then activate
the alarm-reset signal on Input 7. The panel buttons do not reset a Machine
error.

#### Machine settings

The overview page contains two direct options—**Has door** and **Has
workholding**—plus groups for **Door**, **Workholding**, **Programs**, and
**Signals**. The Door and Workholding groups appear only when that equipment
is enabled. The physical emergency-stop switch works independently of Machine
settings.

| Setting or group | Purpose |
| --- | --- |
| Has door / Has workholding | Enable the corresponding simulated device and its start/run checks. |
| Door / Workholding | Configure control style, which position states are reported, simulated travel time, and initial simulated position. |
| Programs | Configure the start mode, completion wait, processing signal behavior, start delay, cycle time, per-program cycle times, and end signal. Some rows depend on the selected start mode. |
| Signals | Choose the active polarity for Machine inputs and most outputs. The alarm output is always active-high. |

The **Feedback** options choose which simulated position outputs are reported;
they do not read physical position sensors. **Static/Pulse** controls how
position status outputs are driven. Program cycle times and travel times are
simulated timing values, not guarantees of physical motion time.

### Gripper

The Gripper screen shows whether the gripper is idle, opening, closing, or
paused by the emergency stop, plus the three position outputs:

| Output | Meaning |
| --- | --- |
| 1 | Gripper open |
| 2 | Gripper closed with part |
| 3 | Gripper closed without part |

Use the program buttons to request open or close. PLC Input 1 requests close
and Input 2 requests open; each PLC request is acted on when it becomes active.
The **Start pos** setting selects the initial position when entering the
program. **Part** selects which closed output represents the gripper's
configured part condition; it is a configuration choice, not a sensor
reading. **Open time** and **Close time** set the simulated movement times.

### Test IO

The Test IO screen displays Inputs 1–8 and Outputs 1–8, each as **ON** or
**OFF**. Its settings list contains one **Output 1** through **Output 8**
option, each with **OFF** and **ON** choices.

To set outputs:

1. In Test IO settings, select an output and press the joystick.
2. Choose **OFF** or **ON** with left/right, then press the joystick to save.
3. Repeat for other outputs, then move right from the settings page to start
   Test IO.
4. Observe the input and output states on the program screen.

The outputs are applied when Test IO starts and are kept in line with their
configured settings while it runs. The input display refreshes while the
program is active.

## 5. Stopping a program

Move left from a program screen to return to its settings. This stops program
processing and turns all PLC outputs off for the active program:

- **Machine** clears its program outputs when stopped, except for a latched
  alarm output while Machine is in an error state.
- **Gripper** turns off its three position outputs.
- **Test IO** turns off all eight outputs.

The Gripper start position and Test IO output settings are retained as
configuration. If you enter those programs again, their configured outputs
are applied again.

The physical emergency-stop switch remains a separate behavior: while a
program is active, it pauses the program and turns its outputs off. Releasing
the switch resumes the paused program; Gripper and Test IO then restore their
current position or configured output states.

## 6. Settings reference

Settings are initialized to their defaults at startup and are not saved across
a power cycle. To change one, select it, press the joystick, choose a value
with left/right, and press the joystick again to save.

### Machine

The Machine overview contains **Has door** and **Has workholding**. The Door
and Workholding groups are shown only when their corresponding equipment is
enabled. In the Programs group, **Finish wait** is shown only when Start mode
is **Program**. The per-program cycle times are used only when **Cycle/pgm**
is **Yes** and that program's override is not **Default**.

#### Overview

| Setting | Choices (default in **bold**) | What it does |
| --- | --- | --- |
| Has door | **Yes**, No | Enables simulated door movement, door status outputs, and door start/run checks. |
| Has workholding | **Yes**, No | Enables simulated workholding movement, status outputs, and workholding start/run checks. |

#### Door group

| Setting | Choices (default in **bold**) | What it does |
| --- | --- | --- |
| Door ctrl | **Static**, Pulse | Static holds the configured open/closed status output while in that position. Pulse reports the position for 100 ms after simulated movement finishes. |
| Door fb | **Both**, Open, Closed, None | Selects which simulated door-position status outputs are reported: both, only open, only closed, or neither. Does not read physical sensors. |
| Door time | 0 s, 1 s, **2 s**, 5 s, 10 s, 30 s, 60 s | Simulated time for the door to move between open and closed. |
| Door init | Open, **Closed** | Simulated door position when Machine starts. |

#### Workholding group

| Setting | Choices (default in **bold**) | What it does |
| --- | --- | --- |
| Hold ctrl | **Static**, Pulse | Static holds the configured open/closed status output while in that position. Pulse reports the position for 100 ms after simulated movement finishes. |
| Hold fb | **Both**, Open, Closed, None | Selects which simulated workholding-position status outputs are reported: both, only open, only closed, or neither. Does not read physical sensors. |
| Hold time | 0 s, **1 s**, 2 s, 5 s, 10 s, 30 s, 60 s | Simulated time for workholding to move between open and closed. |
| Hold init | Open, **Closed** | Simulated workholding position when Machine starts. |

#### Programs group

| Setting | Choices (default in **bold**) | What it does |
| --- | --- | --- |
| Start mode | **Signal**, Program | Signal starts on a request at PLC Input 8 while the selected program code is nonzero. Program starts automatically while a nonzero program code is selected and can repeat cycles after the finish wait. |
| Finish wait | 1 s, **2 s**, 5 s, 10 s, 20 s | Time Machine waits after a completed cycle in Program start mode before returning to idle and allowing another cycle. Only shown for Start mode Program. |
| Proc state | **Proc**, Not proc, Both | Selects the process-state outputs: Proc reports Processing while running; Not proc reports Not processing while idle/not running; Both reports the corresponding output for each state. |
| Delay | 0 s, **0.5 s**, 1 s, 5 s, 30 s | Delay between a valid start request and entering the Processing state. |
| Cycle time | 1 s, 5 s, **15 s**, 1 min, 5 min, 1 h | Default simulated processing duration for a cycle. |
| Cycle/pgm | Yes, **No** | If Yes, use a selected program's non-Default time from Prog1/2/3 time instead of Cycle time. If No, use Cycle time for every program. |
| End signal | Static, **Pulse**, None | Static holds End active while the cycle is Finished; Pulse activates End for 100 ms at completion; None disables End. |
| Prog1 time | **Default**, 1 s, 5 s, 15 s, 1 min, 5 min, 1 h | Cycle-time override for program code 1. Default uses Cycle time. |
| Prog2 time | **Default**, 1 s, 5 s, 15 s, 1 min, 5 min, 1 h | Cycle-time override for program code 2. Default uses Cycle time. |
| Prog3 time | **Default**, 1 s, 5 s, 15 s, 1 min, 5 min, 1 h | Cycle-time override for program code 3. Default uses Cycle time. |

#### Signals group

| Setting | Choices (default in **bold**) | What it does |
| --- | --- | --- |
| In level | **High**, Low | Selects whether PLC inputs are treated as active-high or inverted (active-low). |
| Out level | **High**, Low | Selects the polarity for Machine outputs. Low inverts the normal output signals; the Alarm output remains active-high. |

### Gripper

| Setting | Choices (default in **bold**) | What it does |
| --- | --- | --- |
| Start pos | **Open**, Closed | Simulated gripper position applied when entering the Gripper program. |
| Part | **Without**, With | Selects which closed-position output is used: Output 3 for Without or Output 2 for With. This is a configuration choice, not a part sensor. |
| Open time | 1 s, **2 s**, 5 s, 10 s, 20 s | Simulated duration of an opening movement. |
| Close time | 1 s, **2 s**, 5 s, 10 s, 20 s | Simulated duration of a closing movement. |

### Test IO

Each Test IO output is an independent setting with the same choices. The
selected value is applied when Test IO starts and while it is running.

| Setting | Choices (default in **bold**) | What it does |
| --- | --- | --- |
| Output 1 | **OFF**, ON | Sets PLC Output 1 OFF or ON. |
| Output 2 | **OFF**, ON | Sets PLC Output 2 OFF or ON. |
| Output 3 | **OFF**, ON | Sets PLC Output 3 OFF or ON. |
| Output 4 | **OFF**, ON | Sets PLC Output 4 OFF or ON. |
| Output 5 | **OFF**, ON | Sets PLC Output 5 OFF or ON. |
| Output 6 | **OFF**, ON | Sets PLC Output 6 OFF or ON. |
| Output 7 | **OFF**, ON | Sets PLC Output 7 OFF or ON. |
| Output 8 | **OFF**, ON | Sets PLC Output 8 OFF or ON. |
