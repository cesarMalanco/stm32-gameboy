#ifndef PIXEL_GAME_H
#define PIXEL_GAME_H
#include <stdint.h>
#define PIXEL_Q 256
#define PIXEL_WIN_GOALS 5
#define PIXEL_LEFT 24
#define PIXEL_RIGHT 296
#define PIXEL_TOP 30
#define PIXEL_BOTTOM 233
#define PIXEL_HALF_GLOVE 19
#define PIXEL_HALF_WIDTH 11
#define PIXEL_BALL_R 5
/* Model is independent of STM32, units are 1/256 pixel per 20-ms step. */
typedef enum {PIXEL_SERVE=0,PIXEL_PLAY,PIXEL_RESULT} PixelPhase;
typedef enum {PIXEL_SILENT=0,PIXEL_BOUNCE,PIXEL_GOAL,PIXEL_LOST_GOAL,PIXEL_WIN,PIXEL_LOSS} PixelEvent;
typedef struct {
    int32_t bx,by,vx,vy,player,cpu;
    uint8_t score,opponent,phase,serve_dir;
    uint16_t rallies;
    uint32_t rng;
} PixelGame;
void PixelGame_Init(PixelGame *g,uint32_t seed);
void PixelGame_MovePlayer(PixelGame *g,int32_t target,int32_t max_step);
void PixelGame_Serve(PixelGame *g);
PixelEvent PixelGame_Step(PixelGame *g);
#endif
