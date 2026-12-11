#ifndef KEYBOARD_H
#define KEYBOARD_H
#include<stdint.h>
uint8_t poll_keyboard(void);
char translate_code(uint8_t scancode);
#endif