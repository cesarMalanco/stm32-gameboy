#ifndef POP_GAME_H
#define POP_GAME_H
#include <stdint.h>
#define POP_MAX 64
#define POP_LEVELS 8
#define POP_LEFT 30
#define POP_RIGHT 238
#define POP_FLOOR 174
#define POP_LINE 85
#define POP_SPAWN_Y 35
#define POP_COOLDOWN 65
/* Physics uses pixels and velocities in pixels per fixed 10-ms step. */
typedef struct {float x,y,vx,vy;uint16_t id;uint8_t level,age;} PopPiece;
typedef struct {PopPiece p[POP_MAX];uint32_t rng,score;uint16_t next_id,steps,danger,cooldown;uint8_t count,current,next,over;float aim;} PopGame;
enum {POP_EVENT_NONE=0,POP_EVENT_MERGE=1,POP_EVENT_OVER=2};
extern const uint8_t pop_radius[POP_LEVELS];
void Pop_Init(PopGame *g,uint32_t seed);
void Pop_Aim(PopGame *g,float x);
uint8_t Pop_CanDrop(const PopGame *g);
uint8_t Pop_Drop(PopGame *g);
uint8_t Pop_Step(PopGame *g);
#endif
