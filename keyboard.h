#ifndef KEYBOARD_H
#define KEYBOARD_H
#include<stdbool.h>
#include<stdint.h>
#define CAPS_LOCK_CODE 0x3A
extern bool CAPS_LOCK_STATE;
uint8_t poll_keyboard(void);
char translate_code(uint8_t scancode);
#endif