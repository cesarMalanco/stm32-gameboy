#ifndef BOOT_VISUAL_H
#define BOOT_VISUAL_H
#include <stdint.h>
void BootVisual_Start(uint32_t game);
void BootVisual_Update(uint32_t percent, const char *stage);
void BootVisual_Fail(uint32_t code);
void BootVisual_Stop(void);
#endif
