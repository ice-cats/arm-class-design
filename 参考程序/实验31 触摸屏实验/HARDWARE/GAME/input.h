#ifndef __INPUT_H
#define __INPUT_H

#include "sys.h"

typedef struct {
    u8 left;
    u8 right;
    u8 jump;
} InputState;

void Input_Init(void);
InputState Input_Scan(void);
u8 Input_TouchAny(void);
u8 Input_TouchRestart(void);
u8 Input_TouchStartButton(void);
u8 Input_TouchContinueButton(void);

#endif
