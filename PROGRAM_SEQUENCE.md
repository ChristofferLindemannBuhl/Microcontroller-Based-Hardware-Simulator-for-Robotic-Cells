# Program sequence

## Simple overview

This version shows the main flow without implementation details.

```mermaid
sequenceDiagram
    participant Start as Board startup
    participant RTOS as FreeRTOS
    participant Controller
    participant User as Joystick
    participant Menu
    participant OLED as Display
    participant PlcTask as PLC task
    participant PLC as PLC hardware

    Start->>RTOS: Start the application tasks

    par Navigate and display
        loop While the application runs
            User->>Controller: Move joystick
            Controller->>Controller: Update selected screen or menu item
            Controller->>Menu: Send display update
            Menu->>OLED: Draw menu or detail screen
        end
    and Read PLC inputs
        loop About once per second
            PlcTask->>PLC: Read input states
            PLC-->>PlcTask: Return input byte or error
        end
    end
```

The joystick controls the menu and the display shows the selected view. At the
same time, a separate task reads PLC inputs; those readings are currently
printed for debugging and do not affect the menu.


## Detailed sequence

The diagram below follows `main()` through scheduler startup and then shows the
three FreeRTOS tasks running independently. Repeated sections are task loops;
FreeRTOS schedules them according to priority and availability.

```mermaid
sequenceDiagram
    autonumber
    participant Main as main()
    participant HAL as STM32 HAL / peripherals
    participant RTOS as FreeRTOS scheduler
    participant Queue as MenuQueue
    participant CT as ControllerTask
    participant Controller
    participant ADC as ADC1 + circular DMA
    participant MT as MenuTask
    participant Menu
    participant OLED as SSD1306 OLED (I2C2)
    participant PT as PlcIoTask
    participant Plc as PlcIo
    participant Shield as PLC I/O shield (SPI1)
    participant UART as UART3 / printf

    Main->>HAL: HAL_Init()
    Main->>HAL: Configure system clock
    Main->>HAL: Initialize GPIO, DMA, UART3, USB, I2C2, ADC1, SPI1
    Main->>RTOS: osKernelInitialize()
    Main->>RTOS: MX_FREERTOS_Init()
    RTOS->>Queue: Create queue (16 messages, uint32_t each)
    RTOS->>RTOS: Create ControllerTask (normal)
    RTOS->>RTOS: Create MenuTask (low)
    RTOS->>RTOS: Create PlcIoTask (above normal)
    Main->>RTOS: osKernelStart()

    par Controller task
        RTOS->>CT: StartControllerTask()
        CT->>Controller: Controller_Init()
        Controller->>ADC: Start ADC1 DMA into two-value buffer
        ADC-->>Controller: Continuously refresh Y (rank 1) and X (rank 2)
        Controller->>Queue: Enqueue initial state (menu, item=0)
        loop Every 50 ms
            CT->>Controller: Controller_Process()
            Controller->>ADC: Read latest DMA buffer values
            Note over Controller: Joystick threshold crossings are edge-triggered and each axis unlocks in its center deadzone
            opt Y moved while on main menu
                Controller->>Controller: Move selected item up/down (wrap around)
            end
            opt Y moved on settings screen outside edit mode
                Controller->>Controller: Move selected setting up/down
            end
            opt Controller button pressed on settings screen
                Controller->>Controller: Begin editing or save selected setting
            end
            opt X moved left/right while editing
                Controller->>Controller: Cycle selected setting option
            end
            opt X moved right/left outside edit mode
                Controller->>Controller: Navigate menu -> settings -> item; back reverses
            end
            opt View state changed
                Controller->>Queue: Enqueue screen and packed selection/edit state
            end
            Controller->>RTOS: osDelay(50)
        end
    and Menu task
        RTOS->>MT: StartMenuTask()
        MT->>Menu: Menu_Init()
        Menu->>OLED: Initialize display and clear/update screen over I2C2
        loop Wait for and render updates
            MT->>Menu: Menu_Process()
            Menu->>Queue: Wait indefinitely for one message
            Queue-->>Menu: Return packed screen/item state
            alt screen == 0
                Menu->>Menu: Draw selected item with previous/next entries
            else screen != 0
                Menu->>Menu: Draw selected item's detail screen
            end
            Menu->>OLED: Flush framebuffer over I2C2
            Note over Menu,OLED: Current detail screens are placeholders for Gripper, Door, and Camera.
        end
    and PLC I/O task
        RTOS->>PT: StartPlcIoTask()
        PT->>Plc: PlcIo_Init()
        Plc->>Shield: Disable outputs by setting OUT_EN low and deselecting CS1 and CS2
        loop Every 1000 ms
            PT->>Plc: PlcIo_Process()
            Plc->>Shield: Select input device (CS1 low)
            Plc->>Shield: SPI1 transmit/receive one byte
            alt SPI transfer succeeds
                Shield-->>Plc: One byte of input states
                Plc->>UART: Print "PLC Inputs:" and eight bits
            else SPI transfer fails
                Shield-->>Plc: HAL error
                Plc->>UART: Print "SPI Error"
            end
            Plc->>Shield: Deselect input device (CS1 high)
            Plc->>RTOS: osDelay(1000)
        end
    end
```

## Current data flow

- The controller is the producer of display state. `MenuQueue` carries the
  screen number in the high byte of a 32-bit message, with selected program,
  setting, draft value, and edit state in the remaining bits. Screens `0`, `1`,
  and `2` mean the main menu, settings, and item detail respectively.
- The menu task is the sole queue consumer and OLED renderer. It blocks while
  the queue is empty. Queue sends are non-blocking, and the current code does
  not check whether a send succeeds.
- The controller reads joystick values from an ADC buffer continuously
  refreshed by circular DMA, processes navigation every 50 ms, and queues an
  update only when its view or selection state changes. Per-program setting
  descriptors define names, options, and defaults. The settings manager stores
  the selected option independently per program and exposes its committed
  configured value to program logic.
- The PLC task independently reads one byte from the shield once per 1000 ms.
  It prints the byte or a transfer error to UART3. The input byte is not
  currently passed to the controller or menu. Outputs remain disabled;
  CS2 is initialized but not otherwise used in the current processing loop.
