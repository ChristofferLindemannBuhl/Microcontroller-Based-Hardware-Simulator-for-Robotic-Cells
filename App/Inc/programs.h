#ifndef PROGRAMS_H
#define PROGRAMS_H

#include <stdint.h>
#include "program_settings.h"

#define GRIPPER_SETTING_COUNT 7
#define DOOR_SETTING_COUNT 7
#define CAMERA_SETTING_COUNT 7
#define MACHINE_SETTING_COUNT 21

typedef enum {
    MACHINE_SETTINGS_GROUP_MAIN,
    MACHINE_SETTINGS_GROUP_DOOR,
    MACHINE_SETTINGS_GROUP_WORKHOLDING,
    MACHINE_SETTINGS_GROUP_PROGRAMS,
    MACHINE_SETTINGS_GROUP_SIGNALS
} MachineSettingsGroup_t;

extern const ProgramSettingDescriptor_t Gripper_Settings[GRIPPER_SETTING_COUNT];
extern const ProgramSettingDescriptor_t DoorTemplate_Settings[DOOR_SETTING_COUNT];
extern const ProgramSettingDescriptor_t CameraTemplate_Settings[CAMERA_SETTING_COUNT];
extern const ProgramSettingDescriptor_t Machine_Settings[MACHINE_SETTING_COUNT];

void CameraTemplate_Init(void);
void CameraTemplate_Process(void);
uint32_t CameraTemplate_GetRecordingSeconds(void);

void DoorTemplate_Init(void);
void DoorTemplate_Process(void);
/* Channel numbers are 1-8; invalid channels return 0. */
uint8_t DoorTemplate_GetOutput(uint8_t output_num);
uint8_t DoorTemplate_GetInput(uint8_t input_num);

void Gripper_Init(void);
void Gripper_Process(void);
uint8_t Gripper_GetOutput1(void);

void Machine_Init(void);
void Machine_Process(void);
void Machine_Stop(void);
uint8_t Machine_IsRunning(void);
const char *Machine_GetStatus(void);
const char *Machine_GetDoorStatus(void);
const char *Machine_GetWorkholdingStatus(void);
uint8_t Machine_GetProgramCode(void);
uint8_t MachineSettings_GetMainRowCount(void);
uint8_t MachineSettings_GetMainGroupAtRow(uint8_t row);
uint8_t MachineSettings_GetMainRowForGroup(MachineSettingsGroup_t group);
uint8_t MachineSettings_GetGroupSettingCount(MachineSettingsGroup_t group);
uint8_t MachineSettings_GetSettingIndex(MachineSettingsGroup_t group,
                                        uint8_t row);
const char *MachineSettings_GetGroupName(MachineSettingsGroup_t group);

#endif
