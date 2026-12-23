#include "game.h"
#include <string.h>

static uint32_t random_next(Game *g) {
    uint32_t x=g->rng; x^=x<<13; x^=x>>17; x^=x<<5; return g->rng=x;
}
static int range(Game *g,int lo,int hi) {
    return lo+(int)(random_next(g)%(uint32_t)(hi-lo+1));
}
static float clamp(float x,float lo,float hi) { return x<lo?lo:x>hi?hi:x; }
static Platform *find_platform(Game *g,int id) {
    for(int i=0;i<g->count;i++) if(g->platforms[i].id==id) return &g->platforms[i];
    return 0;
}
static int add_platform(Game *g,float x,float y,float w,PlatformType type,int dir,int route) {
    if(g->count>=MAX_PLATFORMS) return -1;
    Platform p={x,y,w,-1,g->next_id++,dir,route,0,type};
    g->platforms[g->count++]=p;
    return p.id;
}
static void side_ledge(Game *g,float lo,float hi,float y) {
    if(hi-lo<64) return;
    int maxw=(int)(hi-lo); if(maxw>110) maxw=110;
    float w=(float)range(g,64,maxw);
    float x=lo+(float)range(g,0,(int)(hi-lo-w));
    int roll=range(g,0,99);
    PlatformType t=roll<28?STONE:roll<45?CRUMBLE:roll<60?BELT:roll<83?SPIKES:SPRING;
    add_platform(g,x,y,w,t,range(g,0,1)?1:-1,0);
}
static void generate_row(Game *g) {
    float y=g->last_y+(float)range(g,68,94);
    float w=(float)range(g,120,174);
    if(g->pattern_left<=0) {
        g->pattern=range(g,0,3); g->pattern_left=range(g,2,5);
        g->drift=range(g,0,1)?1:-1;
    }
    float dx=0;
    if(g->pattern==0) dx=(float)range(g,-18,18);
    if(g->pattern==1) dx=g->drift*(float)range(g,35,85);
    if(g->pattern==2) { dx=g->drift*(float)range(g,80,140); g->drift= -g->drift; }
    if(g->pattern==3) dx=(float)range(g,-120,120);
    g->pattern_left--;
    float lo=WALL+w/2+12,hi=FIELD_W-WALL-w/2-12;
    float center=g->last_center+dx;
    if(center<lo || center>hi) {
        center=g->last_center-dx;
        if(g->pattern==1) g->drift= -g->drift;
    }
    center=clamp(center,lo,hi);
    Platform *previous=find_platform(g,g->last_route);
    if(previous) {
        float shift=center-g->last_center;
        previous->guide=shift>28?1:shift< -28?-1:0;
    }
    int roll=range(g,0,99);
    PlatformType type=roll<64?STONE:roll<82?CRUMBLE:BELT;
    int dir=range(g,0,1)?1:-1;
    int id=add_platform(g,center-w/2,y,w,type,dir,1);
    if(id<0) return;
    /* Keep optional branches outside the swept corridor between main ledges. */
    float safe_lo=g->last_center-g->last_width/2;
    float safe_hi=g->last_center+g->last_width/2;
    if(center-w/2<safe_lo) safe_lo=center-w/2;
    if(center+w/2>safe_hi) safe_hi=center+w/2;
    float left_hi=safe_lo-24, right_lo=safe_hi+24;
    int left_ok=left_hi-WALL>=64, right_ok=FIELD_W-WALL-right_lo>=64;
    if(range(g,0,99)<72 && (left_ok || right_ok)) {
        int use_left=left_ok && (!right_ok || range(g,0,1));
        side_ledge(g,use_left?WALL:right_lo,use_left?left_hi:FIELD_W-WALL,y);
        if(left_ok && right_ok && range(g,0,99)<25)
            side_ledge(g,use_left?right_lo:WALL,use_left?FIELD_W-WALL:left_hi,y);
    }
    g->last_y=y; g->last_center=center; g->last_width=w; g->last_route=id;
}
void game_reset(Game *g,uint32_t seed,int best) {
    memset(g,0,sizeof(*g));
    g->rng=seed?seed:1; g->life=MAX_LIFE; g->depth=1; g->best=best;
    g->x=(FIELD_W-PLAYER_W)/2.0f; g->y=130; g->deepest=130;
    g->ground=0; g->last_y=130; g->last_center=320; g->last_width=120;
    g->last_route=add_platform(g,260,130,120,STONE,0,1);
    while(g->last_y<FIELD_H+170) generate_row(g);
}
void game_drop(Game *g) {
    if(g->dead || g->ground<0 || !find_platform(g,g->ground)) return;
    g->y+=1; g->vy=60; g->ground= -1;
}
float game_speed(const Game *g,int difficulty) {
    static const float base[]={50,68,86};
    if(difficulty<0 || difficulty>2) difficulty=1;
    return clamp(base[difficulty]+(float)((g->depth-1)/6)*6,base[difficulty],160);
}
int game_step(Game *g,int input,float dt,int difficulty) {
    if(g->dead || dt<=0 || dt>0.05f) return EV_NONE;
    int events=EV_NONE;
    g->elapsed+=dt; g->scroll+=game_speed(g,difficulty)*dt;
    if(g->invuln>0) { g->invuln-=dt; if(g->invuln<0) g->invuln=0; }
    for(int i=0;i<g->count;) {
        Platform *p=&g->platforms[i];
        if(p->type==CRUMBLE && p->timer>=0) p->timer-=dt;
        if(p->y-g->scroll< -48 || (p->type==CRUMBLE && p->timer<0 && p->dir==2)) {
            g->platforms[i]=g->platforms[--g->count]; continue;
        }
        i++;
    }
    while(g->last_y<g->scroll+FIELD_H+150 && g->count<MAX_PLATFORMS-2) generate_row(g);
    Platform *under=find_platform(g,g->ground);
    float dx=(input<0?-1:input>0?1:0)*235.0f;
    if(under && under->type==BELT) dx+=under->dir*66.0f;
    g->x=clamp(g->x+dx*dt,WALL,FIELD_W-WALL-PLAYER_W);
    float old_y=g->y;
    g->vy=clamp(g->vy+900*dt,-400,480);
    float next_y=g->y+g->vy*dt;
    int old_ground=g->ground; g->ground=-1;
    Platform *land=0;
    if(g->vy>=0) {
        for(int i=0;i<g->count;i++) {
            Platform *p=&g->platforms[i];
            if(g->x+PLAYER_W>p->x && g->x<p->x+p->w &&
               old_y<=p->y+0.12f && next_y>=p->y &&
               (!land || p->y<land->y)) land=p;
        }
    }
    /* Count downward travel, including the last step onto a platform.
       Fall damage has its own thresholds and ignores spike invulnerability. */
    float end_y=land?land->y:next_y;
    if(end_y>old_y) g->fall_distance+=end_y-old_y;
    while(g->fall_distance>=FALL_SAFE+g->fall_hits*FALL_STEP && g->life>0) {
        --g->life; ++g->fall_hits; events|=EV_HURT;
    }
    if(land) {
        int hard_landing=g->fall_hits>0;
        g->fall_distance=0; g->fall_hits=0;
        g->y=land->y;
        if(land->type==SPIKES) {
            g->vy=-180;
            if(g->invuln<=0) { g->life-=2; g->invuln=1.15f; events|=EV_HURT; }
        } else if(land->type==SPRING) {
            g->vy=-280; events|=EV_SPRING;
            if(!hard_landing && g->life>0 && g->life<MAX_LIFE) ++g->life;
        } else {
            g->vy=0; g->ground=land->id;
            if(old_ground!=land->id) {
                events|=EV_LAND;
                if(!hard_landing && g->life>0 && g->life<MAX_LIFE) ++g->life;
                if(land->type==CRUMBLE && land->timer<0) {
                    land->timer=0.72f; land->dir=2; events|=EV_CRUMBLE;
                }
            }
        }
    } else {
        g->y=next_y;
    }
    /* Follow a fast descent so a reachable ledge cannot disappear below
       the screen before the player reaches it. Never scroll upward. */
    if(g->y-g->scroll>300) g->scroll=g->y-300;
    if(g->y-g->scroll-PLAYER_H<CEILING) {
        g->y=g->scroll+CEILING+PLAYER_H+3; g->vy=150; g->ground=-1;
        if(g->invuln<=0) { g->life-=2; g->invuln=1.15f; events|=EV_HURT; }
    }
    if(g->y>g->deepest) g->deepest=g->y;
    int depth=1+(int)(clamp(g->deepest-130,0,10000000)/78);
    if(depth>g->depth) { g->depth=depth; events|=EV_DEPTH; }
    if(g->depth>g->best) g->best=g->depth;
    if(g->life<=0) { g->life=0; g->dead=1; g->reason=DEATH_LIFE; }
    if(g->dead) events|=EV_DEAD;
    return events;
}
