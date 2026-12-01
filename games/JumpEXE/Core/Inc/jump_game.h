#ifndef JUMP_GAME_H
#define JUMP_GAME_H
#include <stdint.h>
#define JUMP_PLATFORM_COUNT 26
#define JUMP_PLATFORM_W 60
#define JUMP_PLATFORM_H 20
#define JUMP_GRAVITY 820.0f
#define JUMP_FALL_LIMIT 100.0f
#define JUMP_PARACHUTE_LIMIT 48.0f
#define JUMP_PARACHUTE_MS 400U
#define JUMP_LAND_MS 120U
#define JUMP_BOUNCE 350.0f
#define JUMP_BOOST 520.0f
#define JUMP_SPEED 190.0f
#define JUMP_DT 0.01f
#define JUMP_HALF_W 10.0f
#define JUMP_MIN_X 16.0f
#define JUMP_MAX_X 304.0f
#define JUMP_VIEW_HEIGHT 240
#define JUMP_FOOT_LINE 110.0f
#define JUMP_DEAD_BELOW 46.0f
#define JUMP_STAR_EVERY 5U

typedef struct { float x,y; uint8_t star, route; } JumpPlatform;
typedef enum { JUMP_READY, JUMP_PLAY, JUMP_PAUSED, JUMP_OVER } JumpPhase;
enum { JUMP_EVENT_LAND=1, JUMP_EVENT_STAR=2, JUMP_EVENT_LOST=4 };
typedef struct {
    float x, y, vx, vy, camera, highest;
    uint32_t rng, generated, stars, score;
    uint16_t land_ms, air_ms, boost_ms, fall_ms;
    uint8_t phase, count;
    JumpPlatform p[JUMP_PLATFORM_COUNT];
} JumpGame;
void Jump_Init(JumpGame *g,uint32_t seed);
void Jump_Start(JumpGame *g);
uint8_t Jump_Step(JumpGame *g,float move);
uint8_t Jump_Background(const JumpGame *g);
#endif
