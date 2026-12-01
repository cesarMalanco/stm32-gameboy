#include "run_game.h"
#define Q RUN_Q
static uint32_t next_random(RunGame *g){g->rng=g->rng*1664525u+1013904223u;return g->rng;}
static void spawn(RunGame *g,RunObstacle *o,int32_t x){
 uint32_t r=next_random(g);o->x=x;o->kind=(r>>16)&1u;
 o->w=o->kind==RUN_FLYING?RUN_PTERO_W:RUN_BARREL_W;
 o->h=o->kind==RUN_FLYING?RUN_PTERO_H:RUN_BARREL_H;
}
void RunGame_Init(RunGame *g,uint32_t seed,uint32_t best){
 *g=(RunGame){0};g->rng=seed;g->best=best;g->speed=3*Q;
 spawn(g,&g->obstacles[0],300*Q);spawn(g,&g->obstacles[1],520*Q);
}
RunEvent RunGame_Step(RunGame *g,uint8_t jump){
 if(g->dead)return RUN_SILENT;
 RunEvent event=RUN_SILENT;
 if(jump&&g->elevation==0){g->vy=2176;event=RUN_JUMP;}
 if(g->elevation>0||g->vy>0){
  g->elevation+=g->vy;g->vy-=160;
  if(g->elevation<=0){g->elevation=0;g->vy=0;}
 }
 g->ticks++;g->pose=(g->elevation>0)?0:(g->ticks/5u)&1u;
 /* Speed progresses from 3 to 6 pixels per tick. */
 g->speed=3*Q+(int32_t)(g->score/80u)*64;
 if(g->speed>6*Q)g->speed=6*Q;
 g->distance+=(uint32_t)g->speed;
 uint32_t oldscore=g->score;g->score=g->distance/(10u*Q);
 if(g->score>g->best)g->best=g->score;
 if(event==RUN_SILENT&&g->score/100u!=oldscore/100u)event=RUN_MILESTONE;
 for(unsigned i=0;i<RUN_OBSTACLES;i++)g->obstacles[i].x-=g->speed;
 /* Forgiving body collision box, avoids transparent tail and extremities. */
 int32_t left=(RUN_DINO_X+13)*Q,right=(RUN_DINO_X+38)*Q;
 int32_t top=(RUN_GROUND-RUN_DINO_H+5)*Q-g->elevation;
 int32_t bottom=(RUN_GROUND-4)*Q-g->elevation;
 for(unsigned i=0;i<RUN_OBSTACLES;i++){
  RunObstacle *o=&g->obstacles[i];
  int32_t oy=RunObstacle_Top(o);
  if(right>o->x+2*Q && left<o->x+(o->w-2)*Q &&
     bottom>(oy+3)*Q && top<(oy+o->h-2)*Q){g->dead=1;return RUN_CRASH;}
 }
 for(unsigned i=0;i<RUN_OBSTACLES;i++){
  RunObstacle *o=&g->obstacles[i];
  if(o->x<-(int32_t)(o->w+2)*Q){
   int32_t other=g->obstacles[1-i].x;
   int32_t gap=(190+(int32_t)((next_random(g)>>16)%61u))*Q;
   spawn(g,o,other+gap);
  }
 }
 return event;
}
