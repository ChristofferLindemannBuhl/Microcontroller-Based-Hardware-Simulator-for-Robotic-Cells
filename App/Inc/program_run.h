#ifndef PROGRAM_RUN_H
#define PROGRAM_RUN_H

typedef enum {
    PROGRAM_GRIPPER = 0,
    PROGRAM_DOOR,
    PROGRAM_CAMERA,
    PROGRAM_COUNT
} ProgramId_t;

void ProgramRun_Start(ProgramId_t program);
void ProgramRun_Stop(void);

#endif
