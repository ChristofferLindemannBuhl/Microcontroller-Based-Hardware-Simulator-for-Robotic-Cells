Machine structure:

| feature | options | default |
| :---- | :---- | :---- |
| Has door | yes/no | yes |
| Has workholding | yes/no | yes |
| Has estop | yes/no | yes |

Door:

| feature | option | default |
| :---- | :---- | :---- |
| Io control | Static, pulse | static |
| feedback | Both, only open, only closed, none | both |
| Travel time | 0 \- 60s | 2s |
| Initial state | open/closed | closed |

Workholding

| feature | option | default |
| :---- | :---- | :---- |
| Io control | Static, pulse | static |
| feedback | Both, only open, only closed, none | both |
| Travel time | 0 \- 60s | 1s |
| Initial state | open/closed | closed |
| Part sensor | Yes, no | no |

Programs

| feature | option | default |
| :---- | :---- | :---- |
| Program bits | 2, more? | 2 |
| Start mode | Signal, program select | Signal |
| Finished wait | 1, 2, 5, 10, 20s | 2s |
| Process state | Processing, not processing, both | processing |
| Start delay | 0-30s | 0.5s |
| Cycle time | 1-3600s | 15s |
| Cycle time by program | 1-3600s | optional |
| End signal | Static, pulse, none | pulse |

With **Signal** selected, a non-zero program code and the separate start input
are both required to begin. With **Program** selected, a non-zero program code
starts the machine sequence without the separate start input.
The configured start delay and interlocks still apply in either mode. In
**Program** mode, the machine stays in Finished for the configured finished
wait, then starts another cycle if a non-zero program code is still selected.
The **Finished wait** setting is only shown in **Program** mode. Set the program
code to zero to prevent another automatic cycle.

Safety and alarms  
When the alarm is triggered on the machine, the machine outputs high on alarm output.  
Program currently running on the machine is stopped and not completed. Door and workholding controls are dropped on alarm. Inputs apart from the alarm reset are ignored by the machine. Alarm reset should be an input and a button on the emulator

Signals and timing  
Any inputs and outputs should be configurable to have the active state low or high.  
Any inputs and outputs should be configurable to be static or pulse (unless it is very obvious that it can only be one of those)

Fault injection

- Door stuck  
- Workholding stuck  
- No start (machine doesn’t start after receiving the start command)  
- General alarm  
- Add more if they seem reasonable  
- Reset alarm button is needed with these

Faults should be triggered using buttons on the emulator

The emulator doesn’t handle coordinating door, workholding and process controls, the robot says which action should be taken at which point in time. The emulator needs to keep track if it can execute a command given by the robot:

- the door cannot open while the process is running  
- the process cannot start while the door is opened  
- the workholding needs to be closed before the process can start  
- the workholding cannot be opened while the process is running  
- Machine alarm automatically stops the program and any actions that are ongoing (door, workholding control)

| inputs | outputs |
| :---- | :---- |
| Request door open | Door open state |
| Request door close | Door closed state |
| Request open wh | Wh open state |
| Request close wh | Wh closed state |
| Program select bit 1 | Program running state |
| Program select bit 2 | Program not running state |
| Reset alarm | Program finished |
| Program start | Machine alarm |
