#ifndef KEYBOARD_H
#define KEYBOARD_H
#include<stdbool.h>
#include<stdint.h>
#define CAPS_LOCK_CODE 0x3A

#define LSHIFT_CODE_PRESSED 0x2A
#define LSHIFT_CODE_RELEASED 0xAA
#define RSHIFT_CODE_PRESSED 0x36
#define RSHIFT_CODE_RELEASED 0xB6

extern bool CAPS_LOCK_STATE;
uint8_t poll_keyboard(void);
char translate_code(uint8_t scancode);
#endif