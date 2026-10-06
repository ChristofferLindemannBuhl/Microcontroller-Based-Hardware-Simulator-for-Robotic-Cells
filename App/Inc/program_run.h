#ifndef PROGRAM_RUN_H
#define PROGRAM_RUN_H

typedef enum {
    PROGRAM_GRIPPER = 0,
    PROGRAM_DOOR_TEMPLATE,
    PROGRAM_CAMERA_TEMPLATE,
    PROGRAM_MACHINE,
    PROGRAM_COUNT
} ProgramId_t;

void ProgramRun_Start(ProgramId_t program);
void ProgramRun_Stop(void);

#endif
