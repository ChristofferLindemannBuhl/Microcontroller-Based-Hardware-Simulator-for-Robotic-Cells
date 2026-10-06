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
| Start trigger | Non-zero program bits, separate input | Non-zero program bits |
| Process state | Processing, not processing, both | processing |
| Start delay | 0-30s | 0.5s |
| Cycle time | 1-3600s | 15s |
| Cycle time by program | 1-3600s | optional |
| End signal | Static, pulse, none | pulse |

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
- Add more if they seem reasonable

Faults should be triggered using buttons on the emulator

