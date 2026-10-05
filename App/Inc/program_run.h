#ifndef PROGRAM_RUN_H
#define PROGRAM_RUN_H

typedef enum {
    PROGRAM_GRIPPER = 0,
    PROGRAM_DOOR,
    PROGRAM_CAMERA
} ProgramId_t;

void ProgramRun_Start(ProgramId_t program);
void ProgramRun_Stop(void);

#endif
