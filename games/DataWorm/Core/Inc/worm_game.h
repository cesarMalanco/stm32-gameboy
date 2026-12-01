#ifndef WORM_GAME_H
#define WORM_GAME_H
#include <stdint.h>
#define WORM_COLS 24
#define WORM_ROWS 16
#define WORM_CAPACITY (WORM_COLS*WORM_ROWS)
#define WORM_NO_CELL UINT16_MAX
typedef enum {WORM_UP=0,WORM_RIGHT,WORM_DOWN,WORM_LEFT} WormDir;
typedef enum {WORM_READY=0,WORM_PLAY,WORM_PAUSED,WORM_OVER,WORM_WON} WormPhase;
typedef enum {WORM_NONE=0,WORM_MOVED,WORM_ATE,WORM_CRASH,WORM_FILLED} WormEvent;
typedef struct {
    uint16_t body[WORM_CAPACITY]; /* head at index 0 */
    uint16_t length,food,score;
    uint8_t dir,pending,turn_locked,phase;
    uint32_t rng;
} WormGame;
void Worm_Init(WormGame *g,uint32_t seed);
int Worm_Turn(WormGame *g,WormDir dir);
WormEvent Worm_Step(WormGame *g);
uint32_t Worm_Interval(const WormGame *g);
#endif
