#include "bit_game.h"
#include <string.h>
static uint8_t next(BitGame *g){g->rng=g->rng*1664525u+1013904223u;return (uint8_t)((g->rng>>16)%9u);}
uint16_t Bit_NoteMs(const BitGame *g){unsigned n= g->length>15?15:g->length; return (uint16_t)(520u-15u*n);}
void Bit_Init(BitGame *g,uint32_t seed,uint32_t now){memset(g,0,sizeof(*g));g->rng=seed;g->length=1;g->sequence[0]=next(g);g->lit=BIT_NONE;g->phase=BIT_READY;g->deadline=now+900;}
static int due(uint32_t now,uint32_t deadline){return (int32_t)(now-deadline)>=0;}
BitEvent Bit_Step(BitGame *g,uint32_t now,uint8_t key){
 switch(g->phase){
 case BIT_READY: if(due(now,g->deadline)){g->pos=0;g->lit=g->sequence[0];g->phase=BIT_SHOW_ON;g->deadline=now+Bit_NoteMs(g);return BIT_NOTE;}break;
 case BIT_SHOW_ON: if(due(now,g->deadline)){g->lit=BIT_NONE;g->phase=BIT_SHOW_OFF;g->deadline=now+180;}break;
 case BIT_SHOW_OFF: if(due(now,g->deadline)){if(++g->pos<g->length){g->lit=g->sequence[g->pos];g->phase=BIT_SHOW_ON;g->deadline=now+Bit_NoteMs(g);return BIT_NOTE;}g->pos=0;g->phase=BIT_INPUT;}break;
 case BIT_INPUT: if(key<9){g->lit=key;if(key!=g->sequence[g->pos]){g->phase=BIT_OVER;return BIT_WRONG;}++g->pos;g->phase=BIT_FEEDBACK;g->deadline=now+170;return BIT_NOTE;}break;
 case BIT_FEEDBACK: if(due(now,g->deadline)){g->lit=BIT_NONE;if(g->pos==g->length){g->completed=g->length;if(g->length==BIT_MAX){g->phase=BIT_WIN;return BIT_FINISHED;}g->phase=BIT_ROUND_OK;g->deadline=now+650;return BIT_CORRECT;}g->phase=BIT_INPUT;}break;
 case BIT_ROUND_OK: if(due(now,g->deadline)){g->sequence[g->length]=next(g);++g->length;g->pos=0;g->phase=BIT_READY;g->deadline=now+400;}break;
 default:break;
 }return BIT_SILENT;
}
