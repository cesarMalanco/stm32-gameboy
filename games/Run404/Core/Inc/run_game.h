#ifndef RUN_GAME_H
#define RUN_GAME_H
#include <stdint.h>
#define RUN_Q 256
#define RUN_GROUND 207
#define RUN_DINO_X 36
#define RUN_DINO_W 42
#define RUN_DINO_H 42
#define RUN_OBSTACLES 2
#define RUN_BARREL 0U
#define RUN_FLYING 1U
#define RUN_BARREL_W 23
#define RUN_BARREL_H 30
#define RUN_PTERO_W 36
#define RUN_PTERO_H 16
#define RUN_PTERO_Y 140
/* Fixed-point pixels; one simulation step = 20 ms. */
typedef struct {int32_t x; uint8_t w,h,kind;} RunObstacle;
static inline int RunObstacle_Top(const RunObstacle *o) {
 return o->kind==RUN_FLYING?RUN_PTERO_Y:RUN_GROUND-o->h;
}
typedef struct {
 int32_t elevation,vy,speed;
 uint32_t distance,score,best,ticks,rng;
 RunObstacle obstacles[RUN_OBSTACLES];
 uint8_t dead,pose;
} RunGame;
typedef enum {RUN_SILENT=0,RUN_JUMP,RUN_MILESTONE,RUN_CRASH} RunEvent;
void RunGame_Init(RunGame *g,uint32_t seed,uint32_t best);
RunEvent RunGame_Step(RunGame *g,uint8_t jump);
#endif
