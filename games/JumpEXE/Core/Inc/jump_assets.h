#ifndef JUMP_ASSETS_H
#define JUMP_ASSETS_H
#include <stdint.h>
typedef struct { const uint8_t *pixels; const uint32_t *palette; } JumpBackground;
typedef struct { const uint32_t *pixels; uint8_t w,h; } JumpSprite;
extern const JumpBackground jump_backgrounds[6];
enum { SPR_RISE, SPR_JUMP, SPR_LAND, SPR_BOOST, SPR_STAR, SPR_PLATFORM, SPR_FALL0 };
extern const JumpSprite jump_sprites[32];
extern const uint16_t jump_fall_ms[26];
#endif
