#ifndef PROGRAMS_H
#define PROGRAMS_H

#include <stdint.h>
#include "program_settings.h"

#define GRIPPER_SETTING_COUNT 4
#define IO_TEST_SETTING_COUNT 8
#define MACHINE_SETTING_COUNT 22

typedef enum {
    MACHINE_SETTINGS_GROUP_MAIN,
    MACHINE_SETTINGS_GROUP_DOOR,
    MACHINE_SETTINGS_GROUP_WORKHOLDING,
    MACHINE_SETTINGS_GROUP_PROGRAMS,
    MACHINE_SETTINGS_GROUP_SIGNALS
} MachineSettingsGroup_t;

extern const ProgramSettingDescriptor_t Gripper_Settings[GRIPPER_SETTING_COUNT];
extern const ProgramSettingDescriptor_t Machine_Settings[MACHINE_SETTING_COUNT];
extern const ProgramSettingDescriptor_t TestIo_Settings[IO_TEST_SETTING_COUNT];


// Test program
void TestIo_Init(void);
void TestIo_Process(void);
void TestIo_Stop(void);
void TestIo_Pause(void);
void TestIo_Resume(void);
uint8_t TestIo_GetOutput(uint8_t output_num);
uint8_t TestIo_GetInput(uint8_t input_num);

//Gripper
void Gripper_Init(void);
void Gripper_Process(uint8_t button_events);
void Gripper_Stop(void);
void Gripper_Pause(void);
void Gripper_Resume(void);
uint8_t Gripper_GetOutput(uint8_t output_num);
const char *Gripper_GetStatus(void);

// Machine
void Machine_Init(void);
void Machine_Process(uint8_t button_events);
void Machine_Pause(void);
void Machine_Resume(void);
void Machine_Stop(void);
uint8_t Machine_IsRunning(void);
const char *Machine_GetStatus(void);
const char *Machine_GetDoorStatus(void);
const char *Machine_GetWorkholdingStatus(void);
uint8_t Machine_GetProgramCode(void);
uint8_t Machine_GetDisplayedProgramCode(void);
uint8_t MachineSettings_GetMainRowCount(void);
uint8_t MachineSettings_GetMainGroupAtRow(uint8_t row);
uint8_t MachineSettings_GetMainRowForGroup(MachineSettingsGroup_t group);
uint8_t MachineSettings_GetGroupSettingCount(MachineSettingsGroup_t group);
uint8_t MachineSettings_GetSettingIndex(MachineSettingsGroup_t group, uint8_t row);
const char *MachineSettings_GetGroupName(MachineSettingsGroup_t group);

#endif
