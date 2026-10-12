#ifndef PROGRAM_RUN_H
#define PROGRAM_RUN_H

typedef enum {
    PROGRAM_MACHINE = 0,
    PROGRAM_GRIPPER,
    PROGRAM_DOOR_TEMPLATE,
    PROGRAM_CAMERA_TEMPLATE,
    PROGRAM_COUNT
} ProgramId_t;

void ProgramRun_Start(ProgramId_t program);
void ProgramRun_Stop(void);

#endif
