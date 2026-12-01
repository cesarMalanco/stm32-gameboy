#include "pop_game.h"
#include <string.h>
#if !defined(__ARM_FP) || !(__ARM_FP & 4)
#include <math.h>
#endif
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC optimize ("O2")
#endif
static float root(float x){
#if defined(__ARM_FP) && (__ARM_FP & 4)
    float out; __asm__ volatile("vsqrt.f32 %0, %1" : "=t"(out) : "t"(x)); return out;
#else
    return sqrtf(x);
#endif
}
const uint8_t pop_radius[POP_LEVELS]={7,9,11,14,17,21,26,32};
static float clamp(float x,float a,float b){return x<a?a:x>b?b:x;}
static float ab(float x){return x<0?-x:x;}
static uint32_t rnd(PopGame *g){uint32_t x=g->rng;x^=x<<13;x^=x>>17;x^=x<<5;return g->rng=x;}
static uint8_t random_level(PopGame *g){return (uint8_t)(rnd(g)%3U);}
static void bound(PopPiece *p){
    float r=pop_radius[p->level];
    if(p->x<POP_LEFT+r){p->x=POP_LEFT+r;if(p->vx<0)p->vx=-p->vx*.24f;}
    if(p->x>POP_RIGHT-r){p->x=POP_RIGHT-r;if(p->vx>0)p->vx=-p->vx*.24f;}
    if(p->y>POP_FLOOR-r){p->y=POP_FLOOR-r;if(p->vy>0)p->vy=p->vy>.45f?-p->vy*.16f:0;p->vx*=.76f;}
}
void Pop_Init(PopGame *g,uint32_t seed){memset(g,0,sizeof(*g));g->rng=seed?seed:0x12345678u;g->aim=(POP_LEFT+POP_RIGHT)*.5f;g->current=random_level(g);g->next=random_level(g);g->next_id=1;}
void Pop_Aim(PopGame *g,float x){float r=pop_radius[g->current];g->aim=clamp(x,POP_LEFT+r,POP_RIGHT-r);}
uint8_t Pop_CanDrop(const PopGame *g){
    if(g->over||g->cooldown||g->count>=POP_MAX)return 0;
    for(unsigned i=0;i<g->count;i++){const PopPiece *p=&g->p[i];float dx=p->x-g->aim,dy=p->y-POP_SPAWN_Y,r=pop_radius[p->level]+pop_radius[g->current]+1.0f;if(dx*dx+dy*dy<r*r)return 0;}
    return 1;
}
uint8_t Pop_Drop(PopGame *g){
    if(!Pop_CanDrop(g))return 0;
    g->p[g->count++]=(PopPiece){.x=g->aim,.y=POP_SPAWN_Y,.level=g->current,.id=g->next_id++};
    g->current=g->next;g->next=random_level(g);g->cooldown=POP_COOLDOWN;Pop_Aim(g,g->aim);return 1;
}
static void merge(PopGame *g,unsigned i,unsigned j){
    PopPiece *a=&g->p[i],*b=&g->p[j];
    a->x=(a->x+b->x)*.5f;a->y=(a->y+b->y)*.5f;
    a->vx=(a->vx+b->vx)*.35f;a->vy=(a->vy+b->vy)*.35f;
    a->level++;a->age=0; a->id=g->next_id++;
    g->score+=10U*(1U<<a->level);bound(a);
    g->p[j]=g->p[--g->count];
}
uint8_t Pop_Step(PopGame *g){
    if(g->over)return POP_EVENT_NONE;
    uint8_t events=0;g->steps++;if(g->cooldown)g->cooldown--;
    for(unsigned i=0;i<g->count;i++){
        PopPiece *p=&g->p[i];if(p->age<255)p->age++;
        p->vy=clamp(p->vy+.105f,-3.4f,3.4f);p->vx=clamp(p->vx*.994f,-3.4f,3.4f);
        p->x+=p->vx;p->y+=p->vy;bound(p);
    }
    /* Iterative position correction + normal impulse. No attraction or grid snap. */
    for(unsigned pass=0;pass<6;pass++){
        for(unsigned i=0;i<g->count;i++){
            for(unsigned j=i+1;j<g->count;j++){
                PopPiece *a=&g->p[i],*b=&g->p[j];float dx=b->x-a->x,dy=b->y-a->y;
                float r=pop_radius[a->level]+pop_radius[b->level];
                if(ab(dx)>r||ab(dy)>r)continue;
                float d2=dx*dx+dy*dy;if(d2>r*r)continue;
                if(a->level==b->level && a->level+1<POP_LEVELS && a->age>=3 && b->age>=3){merge(g,i,j);events|=POP_EVENT_MERGE;j--;continue;}
                float d=root(d2),nx,ny;
                if(d<.001f){nx=1;ny=0;d=0;}else{nx=dx/d;ny=dy/d;}
                float ra=pop_radius[a->level],rb=pop_radius[b->level];
                float wa=1.f/(ra*ra),wb=1.f/(rb*rb),sum=wa+wb;
                float pen=r-d;if(pen>.04f){float correction=(pen-.04f)*.82f/sum;a->x-=nx*correction*wa;a->y-=ny*correction*wa;b->x+=nx*correction*wb;b->y+=ny*correction*wb;}
                float rvx=b->vx-a->vx,rvy=b->vy-a->vy,v=rvx*nx+rvy*ny;
                if(v<0){float impulse=-(v<-.5f?1.14f:1.f)*v/sum;a->vx-=nx*impulse*wa;a->vy-=ny*impulse*wa;b->vx+=nx*impulse*wb;b->vy+=ny*impulse*wb;
                    float tangent=-rvx*ny+rvy*nx;float friction=clamp(-tangent/sum,-impulse*.22f,impulse*.22f);a->vx+=ny*friction*wa;a->vy-=nx*friction*wa;b->vx-=ny*friction*wb;b->vy+=nx*friction*wb;}
            }
        }
        for(unsigned i=0;i<g->count;i++)bound(&g->p[i]);
    }
    uint8_t danger=0;
    for(unsigned i=0;i<g->count;i++){
        PopPiece *p=&g->p[i];
        /* Fresh drops get time to descend; only a sustained high pile loses. */
        if(p->age>=65 && p->y-pop_radius[p->level]<POP_LINE)danger=1;
        if(ab(p->vx)<.015f)p->vx=0;
    }
    if(danger){if(g->danger<120)g->danger++;}else g->danger=0;
    if(g->danger>=120 || g->count>=POP_MAX){g->over=1;events|=POP_EVENT_OVER;}
    return events;
}
