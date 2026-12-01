#include "worm_game.h"
#include <string.h>
static uint32_t random_next(WormGame *g){uint32_t x=g->rng;x^=x<<13;x^=x>>17;x^=x<<5;return g->rng=x;}
static void place_food(WormGame *g){
    uint8_t used[WORM_CAPACITY]={0};
    for(uint16_t i=0;i<g->length;i++)used[g->body[i]]=1;
    uint16_t free_count=WORM_CAPACITY-g->length;
    g->food=WORM_NO_CELL;
    if(!free_count)return;
    uint16_t n=(uint16_t)(random_next(g)%free_count);
    for(uint16_t i=0;i<WORM_CAPACITY;i++)if(!used[i]){if(!n){g->food=i;return;}n--;}
}
void Worm_Init(WormGame *g,uint32_t seed){
    memset(g,0,sizeof(*g));g->rng=seed?seed:0x13579BDFU;
    g->length=4;g->dir=g->pending=WORM_RIGHT;g->phase=WORM_READY;
    for(uint16_t i=0;i<g->length;i++)g->body[i]=(WORM_ROWS/2)*WORM_COLS+WORM_COLS/2-i;
    place_food(g);
}
int Worm_Turn(WormGame *g,WormDir dir){
    if((unsigned)dir>WORM_LEFT || g->turn_locked || ((dir+2)&3)==g->dir)return 0;
    if(dir!=g->dir){g->pending=(uint8_t)dir;g->turn_locked=1;}
    return 1;
}
WormEvent Worm_Step(WormGame *g){
    if(g->phase!=WORM_PLAY)return WORM_NONE;
    g->dir=g->pending;g->turn_locked=0;
    int x=g->body[0]%WORM_COLS,y=g->body[0]/WORM_COLS;
    switch(g->dir){case WORM_UP:y--;break;case WORM_RIGHT:x++;break;case WORM_DOWN:y++;break;case WORM_LEFT:x--;break;}
    if(x<0||x>=WORM_COLS||y<0||y>=WORM_ROWS){g->phase=WORM_OVER;return WORM_CRASH;}
    uint16_t next=(uint16_t)(y*WORM_COLS+x);int eat=next==g->food;
    /* The last cell is vacated this step unless the snake grows. */
    for(uint16_t i=0;i<g->length-(eat?0:1);i++)if(g->body[i]==next){g->phase=WORM_OVER;return WORM_CRASH;}
    if(eat)g->length++;
    for(uint16_t i=g->length-1;i>0;i--)g->body[i]=g->body[i-1];
    g->body[0]=next;
    if(!eat)return WORM_MOVED;
    g->score+=10;
    if(g->length==WORM_CAPACITY){g->food=WORM_NO_CELL;g->phase=WORM_WON;return WORM_FILLED;}
    place_food(g);return WORM_ATE;
}
uint32_t Worm_Interval(const WormGame *g){uint32_t gain=(g->score/10U)*6U;return gain>=105U?75U:180U-gain;}
