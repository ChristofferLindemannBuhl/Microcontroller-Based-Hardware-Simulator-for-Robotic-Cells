# Program and PLC I/O implementation checklist

This checklist is for when the menu programs are ready to do more than display
placeholder information. Keep PLC I/O testing separate and complete it before
changing the PLC task to on-demand operation.

## 1. Test and understand PLC I/O first

- [ ] Verify SPI communication with the PLC I/O hardware.
- [ ] Confirm which bits correspond to each physical input and output.
- [ ] Test output behavior, including the startup-safe state and what happens
  after communication errors.
- [ ] Decide whether any inputs must be monitored continuously for safety or
  other timing requirements.
- [ ] Record the expected SPI read/write behavior and timing.

## 2. Define program and task responsibilities

- [ ] Keep `ControllerTask` responsible for joystick/navigation input.
- [ ] Keep one task responsible for OLED drawing so multiple tasks cannot
  update the display at the same time.
- [ ] Add a `ProgramTask` (or similarly named task) to manage the active menu
  program, if program logic needs to run independently of menu rendering.
- [ ] Treat each menu program (for example Gripper, Door, Camera) as a separate
  module, not automatically as its own FreeRTOS task.
- [ ] Specify the lifecycle for each program: enter/initialize, process while
  active, and exit/cleanup.
- [ ] Make browsing/highlighting an item distinct from explicitly entering it.

## 3. Define communication between tasks and modules

- [ ] Decide how the controller tells the menu/program manager about
  navigation, enter, and back actions.
- [ ] Decide how the program manager tells the display task what screen/state
  to show. Do not have two tasks consume the same queue expecting each to get
  every message.
- [ ] Define PLC I/O request and response messages if PLC access will be
  on-demand.
- [ ] Keep SPI and PLC hardware access owned by `PlcIoTask`; programs should
  request I/O through the chosen interface.
- [ ] Choose and document how request results and communication errors are
  reported to the requesting program.

## 4. Implement and verify incrementally

- [ ] Add the program/task interfaces and message types.
- [ ] Implement one simple program first, including enter, active processing,
  display updates, and back-to-menu behavior.
- [ ] Verify the program manager blocks while no program is active and wakes
  when a program is entered.
- [ ] If PLC I/O is confirmed safe to perform on demand, change `PlcIoTask` to
  wait for requests and return results; otherwise keep the required periodic
  monitoring.
- [ ] Test queue-full/error cases and task transitions, not only the normal
  path.
- [ ] Confirm that menu navigation and display behavior still work while the
  PLC task and program are active.
- [ ] Add the remaining program modules after the first end-to-end flow works.
