#ifndef GALAXY_GAME_H
#define GALAXY_GAME_H
#include <stdint.h>
#define GG_ROWS 4
#define GG_COLS 7
#define GG_COUNT 28
#define GG_PITCH_X 34
#define GG_PITCH_Y 25
#define GG_ENEMY_W 24
#define GG_ENEMY_H 24
#define GG_SHIP_W 36
#define GG_SHIP_H 36
#define GG_SHIP_Y 198
#define GG_PLAYER_SHOTS 6
#define GG_ENEMY_SHOTS 8
#define GG_TOP 24
#define GG_W 320
#define GG_H 240
#define GG_ALL ((1u<<GG_COUNT)-1u)
typedef struct {int16_t x,y;uint8_t active;} GGBullet;
typedef struct {
    uint32_t alive,score,rng;
    uint16_t wave,shot_wait,enemy_wait,move_wait,invuln;
    int16_t ship_x,fx,fy;
    int8_t dir;
    uint8_t lives,over;
    GGBullet shots[GG_PLAYER_SHOTS], hostile[GG_ENEMY_SHOTS];
} GalaxyGame;
enum {GG_FIRE=1, GG_HIT=2, GG_DAMAGE=4, GG_WAVE=8, GG_OVER=16};
void Galaxy_Init(GalaxyGame *g,uint32_t seed);
uint8_t Galaxy_Step(GalaxyGame *g,int target,uint8_t fire);
#endif
