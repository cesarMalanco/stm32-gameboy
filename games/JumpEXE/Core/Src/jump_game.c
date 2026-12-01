#include "jump_game.h"
#include <string.h>
static float clampf(float v,float lo,float hi){return v<lo?lo:v>hi?hi:v;}
static float absf(float v){return v<0?-v:v;}
static uint32_t rnd(JumpGame *g){uint32_t x=g->rng;x^=x<<13;x^=x>>17;x^=x<<5;return g->rng=x;}
/* Split the legal horizontal span into three zones. Prefer zones with
   fewer recent platforms, then randomly sample a legal coordinate there.
   Unlike clamping a random walk, this never piles probability onto edges. */
static uint8_t zone(int x){return x<118?0U:x<203?1U:2U;}
static uint8_t legalX(int x,float prev,float next,float minSep,uint8_t extra){
    if(!extra)return 1;
    return absf((float)x-prev)>=minSep && absf((float)x-next)>=minSep &&
           absf((float)x-prev)<=105.0f && absf((float)x-next)<=105.0f;
}
static int pickX(JumpGame *g,int lo,int hi,float prev,float next,float minSep,uint8_t extra){
    uint8_t used[3]={0,0,0};uint16_t available[3]={0,0,0};
    uint8_t first=g->count>6U?g->count-6U:0U;
    for(uint8_t i=first;i<g->count;i++)used[zone((int)g->p[i].x)]++;
    if(extra)used[zone((int)next)]++;
    for(int x=lo;x<=hi;x++)if(legalX(x,prev,next,minSep,extra))available[zone(x)]++;
    uint8_t best=255U,choices[3],n=0;
    for(uint8_t z=0;z<3;z++)if(available[z]){
        if(used[z]<best){best=used[z];n=0;}
        if(used[z]==best)choices[n++]=z;
    }
    if(!n)return -1;
    uint8_t z=choices[rnd(g)%n];uint16_t index=(uint16_t)(rnd(g)%available[z]);
    for(int x=lo;x<=hi;x++)if(zone(x)==z && legalX(x,prev,next,minSep,extra)){
        if(index==0)return x;
        index--;
    }
    return -1;
}
/* Main route stays reachable; early optional platforms provide alternate paths.
   Only the main route determines the next altitude and the star cadence. */
static void extend(JumpGame *g){
    while(g->count && g->count<JUMP_PLATFORM_COUNT && g->p[g->count-1].y<g->camera+285.0f){
        JumpPlatform prev=g->p[g->count-1];
        float difficulty=clampf((prev.y-28.0f)/2200.0f,0.0f,1.0f);
        float gap=32.0f+24.0f*difficulty+(float)(rnd(g)%9U); /* 32-40 -> 56-64 */
        int range=65+(int)(35.0f*difficulty);
        int lo=(int)clampf(prev.x-range,32,288),hi=(int)clampf(prev.x+range,32,288);
        float x=(float)pickX(g,lo,hi,prev.x,0,0,0);
        /* Keep the original optional platform frequency and spacing rules. */
        float extras=clampf(1.0f-(prev.y-28.0f)/1500.0f,0.0f,1.0f);
        if(g->count+1U<JUMP_PLATFORM_COUNT && (rnd(g)%100U)<(uint32_t)(extras*100.0f)){
            float minSep=gap*0.5f<JUMP_PLATFORM_H?64.0f:36.0f;
            int sx=pickX(g,32,288,prev.x,x,minSep,1);
            if(sx>=0)g->p[g->count++]=(JumpPlatform){(float)sx,prev.y+gap*0.5f,0,0};
        }
        g->generated++;
        g->p[g->count++]=(JumpPlatform){x,prev.y+gap,(uint8_t)(g->generated%JUMP_STAR_EVERY==0U),1};
    }
}
void Jump_Init(JumpGame *g,uint32_t seed){
    memset(g,0,sizeof(*g));g->rng=seed?seed:0xA551F12DU;
    g->phase=JUMP_READY;g->x=160;g->y=28;g->highest=28;
    g->p[0]=(JumpPlatform){160,28,0,1};g->count=1;extend(g);
}
void Jump_Start(JumpGame *g){if(g->phase==JUMP_READY){g->phase=JUMP_PLAY;g->vy=JUMP_BOUNCE;g->land_ms=JUMP_LAND_MS;}}
static void age(uint16_t *p){*p=*p>10?*p-10:0;}
uint8_t Jump_Step(JumpGame *g,float move){
    if(g->phase!=JUMP_PLAY)return 0;
    uint8_t event=0;
    age(&g->land_ms);age(&g->boost_ms);
    if(g->air_ms<60000)g->air_ms+=10;
    move=clampf(move,-1,1);
    float oldx=g->x,oldy=g->y;
    float target=move*JUMP_SPEED;
    /* Fast but smooth steering; no teleport on touch. */
    g->vx+=(target-g->vx)*0.38f;
    g->x=clampf(g->x+g->vx*JUMP_DT,JUMP_MIN_X,JUMP_MAX_X);
    if((g->x==JUMP_MIN_X&&g->vx<0)||(g->x==JUMP_MAX_X&&g->vx>0))g->vx=0;
    g->vy-=JUMP_GRAVITY*JUMP_DT;
    /* Count continuous DESCENT, not time since takeoff. Limit the normal
       descent so a missed landing leaves time to deploy the parachute. */
    if(g->vy<0.0f){
        if(g->fall_ms<60000U)g->fall_ms+=10U;
        float limit=g->fall_ms>=JUMP_PARACHUTE_MS?JUMP_PARACHUTE_LIMIT:JUMP_FALL_LIMIT;
        if(g->vy < -limit)g->vy=-limit;
    }else g->fall_ms=0;
    g->y+=g->vy*JUMP_DT;
    /* Swept one-way platform landing: only the downward crossing of the top. */
    if(g->vy<0){
        int hit=-1;float best=-1.0e30f;
        for(uint8_t i=0;i<g->count;i++){
            JumpPlatform *p=&g->p[i];
            if(oldy>=p->y && g->y<=p->y && oldy>g->y){
                float t=(oldy-p->y)/(oldy-g->y);
                float cx=oldx+(g->x-oldx)*t;
                if(absf(cx-p->x)<JUMP_PLATFORM_W/2.0f+JUMP_HALF_W && p->y>best){hit=i;best=p->y;}
            }
        }
        if(hit>=0){g->y=best;g->vy=JUMP_BOUNCE;g->land_ms=JUMP_LAND_MS;g->air_ms=0;g->fall_ms=0;event|=JUMP_EVENT_LAND;}
    }
    /* Stars are consumable only once; they grant a stronger automatic jump. */
    for(uint8_t i=0;i<g->count;i++){
        JumpPlatform *p=&g->p[i];
        if(p->star && absf(g->x-p->x)<19.0f && absf((g->y+13.0f)-(p->y+20.0f))<20.0f){
            p->star=0;g->stars++;g->vy=JUMP_BOOST;g->boost_ms=300;g->land_ms=0;g->air_ms=0;g->fall_ms=0;event|=JUMP_EVENT_STAR;break;
        }
    }
    if(g->y>g->highest)g->highest=g->y;
    if(g->y-g->camera>JUMP_VIEW_HEIGHT-JUMP_FOOT_LINE)g->camera=g->y-(JUMP_VIEW_HEIGHT-JUMP_FOOT_LINE);
    g->score=(uint32_t)(g->highest-28.0f)+g->stars*50U;
    /* Cull only platforms below the view; maintain a continuous reachable chain. */
    uint8_t n=0;while(n<g->count && g->p[n].y<g->camera-45.0f)n++;
    if(n && n<g->count){memmove(g->p,g->p+n,(g->count-n)*sizeof(g->p[0]));g->count-=n;}
    extend(g);
    if(g->y<g->camera-JUMP_DEAD_BELOW){g->phase=JUMP_OVER;event|=JUMP_EVENT_LOST;}
    return event;
}
uint8_t Jump_Background(const JumpGame *g){
    if(g->camera<180.0f)return 3; /* initial screen only */
    return (uint8_t)(4U+((uint32_t)(g->camera-180.0f)/260U)%2U);
}
