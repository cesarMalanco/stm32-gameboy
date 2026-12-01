#include "pixel_game.h"
#define Q PIXEL_Q
static int32_t clamp(int32_t v,int32_t lo,int32_t hi){return v<lo?lo:v>hi?hi:v;}
static int32_t abs32(int32_t v){return v<0?-v:v;}
static int32_t move(int32_t cur,int32_t target,int32_t step){return cur+clamp(target-cur,-step,step);}
static uint32_t random_next(PixelGame *g){g->rng=g->rng*1664525u+1013904223u;return g->rng;}
static void reset_ball(PixelGame *g){g->bx=160*Q;g->by=132*Q;g->vx=0;g->vy=0;g->rallies=0;}
void PixelGame_Init(PixelGame *g,uint32_t seed){*g=(PixelGame){0};g->rng=seed;g->player=g->cpu=132*Q;g->phase=PIXEL_SERVE;g->serve_dir=1;reset_ball(g);}
void PixelGame_MovePlayer(PixelGame *g,int32_t target,int32_t max_step){
    target=clamp(target,(PIXEL_TOP+PIXEL_HALF_GLOVE)*Q,(PIXEL_BOTTOM-PIXEL_HALF_GLOVE)*Q);
    g->player=move(g->player,target,max_step);
}
void PixelGame_Serve(PixelGame *g){
    if(g->phase!=PIXEL_SERVE)return;
    g->vx=(g->serve_dir?1:-1)*3*Q;
    g->vy=(random_next(g)&0x10000u)?(Q+Q/2):-(Q+Q/2);
    g->phase=PIXEL_PLAY;
}
static void reflect(PixelGame *g,int32_t center,int direction){
    int32_t off=clamp(g->by-center,-PIXEL_HALF_GLOVE*Q,PIXEL_HALF_GLOVE*Q);
    int32_t speed=clamp(abs32(g->vx)+Q/4,3*Q,7*Q);
    g->vx=direction*speed;
    g->vy=clamp((off*5)/PIXEL_HALF_GLOVE,-5*Q,5*Q);
    if(abs32(g->vy)<Q/2)g->vy=(g->vy<0?-1:1)*Q/2;
    g->rallies++;
}
PixelEvent PixelGame_Step(PixelGame *g){
    if(g->phase!=PIXEL_PLAY)return PIXEL_SILENT;
    /* CPU follows only when the ball comes toward it; its top speed is lower. */
    int32_t aim=(g->vx>0)?g->by:132*Q;
    /* Small deterministic tracking error makes the CPU beatable. */
    if(g->vx>0)aim+=((g->rallies&1u)?8:-8)*Q;
    aim=clamp(aim,(PIXEL_TOP+PIXEL_HALF_GLOVE)*Q,(PIXEL_BOTTOM-PIXEL_HALF_GLOVE)*Q);
    g->cpu=move(g->cpu,aim,2*Q);
    int32_t ox=g->bx;
    g->bx+=g->vx;g->by+=g->vy;
    PixelEvent event=PIXEL_SILENT;
    if(g->by<(PIXEL_TOP+PIXEL_BALL_R)*Q){g->by=2*(PIXEL_TOP+PIXEL_BALL_R)*Q-g->by;g->vy=-g->vy;event=PIXEL_BOUNCE;}
    if(g->by>(PIXEL_BOTTOM-PIXEL_BALL_R)*Q){g->by=2*(PIXEL_BOTTOM-PIXEL_BALL_R)*Q-g->by;g->vy=-g->vy;event=PIXEL_BOUNCE;}
    const int32_t l=(PIXEL_LEFT+PIXEL_HALF_WIDTH+PIXEL_BALL_R)*Q;
    const int32_t r=(PIXEL_RIGHT-PIXEL_HALF_WIDTH-PIXEL_BALL_R)*Q;
    const int32_t reach=(PIXEL_HALF_GLOVE+PIXEL_BALL_R)*Q;
    if(g->vx<0 && ox>=l && g->bx<=l && abs32(g->by-g->player)<=reach){g->bx=l;reflect(g,g->player,1);event=PIXEL_BOUNCE;}
    else if(g->vx>0 && ox<=r && g->bx>=r && abs32(g->by-g->cpu)<=reach){g->bx=r;reflect(g,g->cpu,-1);event=PIXEL_BOUNCE;}
    /* Like Pong, crossing either end line anywhere counts as a goal. */
    if(g->bx<=(10+PIXEL_BALL_R)*Q){g->opponent++;g->serve_dir=1;event=PIXEL_LOST_GOAL;}
    else if(g->bx>=(309-PIXEL_BALL_R)*Q){g->score++;g->serve_dir=0;event=PIXEL_GOAL;}
    if(event==PIXEL_GOAL||event==PIXEL_LOST_GOAL){
        reset_ball(g);g->player=g->cpu=132*Q;
        if(g->score>=PIXEL_WIN_GOALS){g->phase=PIXEL_RESULT;return PIXEL_WIN;}
        if(g->opponent>=PIXEL_WIN_GOALS){g->phase=PIXEL_RESULT;return PIXEL_LOSS;}
        g->phase=PIXEL_SERVE;
    }
    return event;
}
