#include "galaxy_game.h"
#include <string.h>
static uint32_t random_next(GalaxyGame *g){g->rng=g->rng*1664525u+1013904223u;return g->rng;}
static int clamp(int v,int lo,int hi){return v<lo?lo:v>hi?hi:v;}
static void wave_start(GalaxyGame *g){
    g->alive=GG_ALL;g->fx=45;g->fy=32;g->dir=1;g->move_wait=0;g->shot_wait=0;g->enemy_wait=45;
    memset(g->shots,0,sizeof(g->shots));memset(g->hostile,0,sizeof(g->hostile));
}
void Galaxy_Init(GalaxyGame *g,uint32_t seed){memset(g,0,sizeof(*g));g->rng=seed;g->wave=1;g->lives=3;g->ship_x=160;wave_start(g);}
static int hit(int x,int y,int l,int t,int w,int h){return x+2>=l && x-2<l+w && y+4>=t && y-4<t+h;}
uint8_t Galaxy_Step(GalaxyGame *g,int target,uint8_t fire){
    if(g->over)return 0;
    uint8_t ev=0;
    g->ship_x=clamp(target,GG_SHIP_W/2,GG_W-GG_SHIP_W/2);
    if(g->shot_wait)g->shot_wait--;
    if(g->invuln)g->invuln--;
    if(fire&&!g->shot_wait){for(int i=0;i<GG_PLAYER_SHOTS;i++)if(!g->shots[i].active){g->shots[i]=(GGBullet){g->ship_x,GG_SHIP_Y-4,1};g->shot_wait=9;ev|=GG_FIRE;break;}}
    int count=0,minc=GG_COLS,maxc=0,maxr=0;
    for(int i=0;i<GG_COUNT;i++)if(g->alive&(1u<<i)){int r=i/GG_COLS,c=i%GG_COLS;count++;if(c<minc)minc=c;if(c>maxc)maxc=c;if(r>maxr)maxr=r;}
    int interval=clamp(5+count/5-(int)(g->wave/2),2,11);
    if(++g->move_wait>=interval){
        g->move_wait=0;
        int nx=g->fx+g->dir*(2+clamp(g->wave/4,0,3));
        if(nx+minc*GG_PITCH_X<7 || nx+maxc*GG_PITCH_X+GG_ENEMY_W>313){g->dir=-g->dir;g->fy+=8;}
        else g->fx=nx;
    }
    if(g->fy+maxr*GG_PITCH_Y+GG_ENEMY_H>=GG_SHIP_Y+8){g->over=1;g->lives=0;return GG_OVER;}
    for(int b=0;b<GG_PLAYER_SHOTS;b++){
        GGBullet *p=&g->shots[b];if(!p->active)continue;
        p->y-=6;if(p->y<GG_TOP){p->active=0;continue;}
        for(int i=GG_COUNT-1;i>=0;i--)if(g->alive&(1u<<i)){
            int x=g->fx+(i%GG_COLS)*GG_PITCH_X,y=g->fy+(i/GG_COLS)*GG_PITCH_Y;
            if(hit(p->x,p->y,x+2,y+2,20,20)){g->alive&=~(1u<<i);p->active=0;g->score+=(GG_ROWS-i/GG_COLS)*10;ev|=GG_HIT;break;}
        }
    }
    if(!g->alive){if(g->wave<999)g->wave++;wave_start(g);return ev|GG_WAVE;}
    if(g->enemy_wait)g->enemy_wait--;
    if(!g->enemy_wait){
        int start=random_next(g)%GG_COLS;
        for(int c0=0;c0<GG_COLS;c0++){
            int c=(start+c0)%GG_COLS,i;
            for(i=(GG_ROWS-1)*GG_COLS+c;i>=0;i-=GG_COLS)if(g->alive&(1u<<i))break;
            if(i<0)continue;
            for(int b=0;b<GG_ENEMY_SHOTS;b++)if(!g->hostile[b].active){g->hostile[b]=(GGBullet){g->fx+c*GG_PITCH_X+12,g->fy+(i/GG_COLS)*GG_PITCH_Y+23,1};break;}
            break;
        }
        g->enemy_wait=clamp(48-(int)g->wave*3,13,48)+(random_next(g)%22);
    }
    for(int b=0;b<GG_ENEMY_SHOTS;b++){
        GGBullet *p=&g->hostile[b];if(!p->active)continue;
        p->y+=3+clamp(g->wave/4,0,3);
        if(p->y>=GG_H){p->active=0;continue;}
        if(!g->invuln&&hit(p->x,p->y,g->ship_x-12,GG_SHIP_Y+7,24,22)){
            p->active=0;g->lives--;ev|=GG_DAMAGE;g->invuln=75;
            if(!g->lives){g->over=1;return ev|GG_OVER;}
        }
    }
    return ev;
}
