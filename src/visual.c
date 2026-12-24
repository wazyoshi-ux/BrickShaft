#define BRICK_MENU_UNIT 2
#include "brick_menu.h"
#include "visual.h"
#include "font.h"
#include <stdio.h>

static SDL_Renderer *r;
static float clock_time,flash;
static unsigned int rng=137;
typedef struct { float x,y,vx,vy,life; int tint; } Spark;
static Spark sparks[100];
static unsigned int random_u(void) { rng=rng*1664525u+1013904223u; return rng; }
static float unit(void) { return (random_u()>>8)/16777216.0f; }
static void col(int a,int b,int c) { SDL_SetRenderDrawColor(r,a,b,c,255); }
static void box(int x,int y,int w,int h) { SDL_Rect q={x,y,w,h}; SDL_RenderFillRect(r,&q); }
static void paint(int x,int y,int w,int h,int a,int b,int c) { col(a,b,c); box(x,y,w,h); }
static void text(int x,int y,int s,const char *p) {
    for(;*p;p++,x+=6*s) {
        int n=-1;
        if(*p>='0'&&*p<='9') n=*p-'0';
        if(*p>='A'&&*p<='Z') n=10+*p-'A';
        if(*p=='-') { box(x,y+3*s,5*s,s); continue; }
        if(n<0) continue;
        for(int j=0;j<7;j++) for(int i=0;i<5;i++)
            if(font5x7[n][j]&(1<<(4-i))) box(x+i*s,y+j*s,s,s);
    }
}
void visual_init(SDL_Renderer *renderer) { r=renderer; }
void visual_tick(float dt) {
    if(dt>0.05f) dt=0.05f;
    clock_time+=dt; flash-=dt; if(flash<0) flash=0;
    for(int i=0;i<100;i++) if(sparks[i].life>0) {
        Spark *p=&sparks[i]; p->life-=dt; p->x+=p->vx*dt; p->y+=p->vy*dt; p->vy+=220*dt;
    }
}
int visual_active(void) {
    if(flash>0) return 1;
    for(int i=0;i<100;i++) if(sparks[i].life>0) return 1;
    return 0;
}
void visual_burst(const Game *g,int kind) {
    int n=kind==2?65:kind==1?24:10;
    if(kind==2) flash=0.38f;
    for(int k=0;k<n;k++) {
        int slot=-1;
        for(int i=0;i<100;i++) if(sparks[i].life<=0) { slot=i; break; }
        if(slot<0) break;
        Spark *p=&sparks[slot];
        p->x=g->x+PLAYER_W/2; p->y=HUD_H+g->y-g->scroll-PLAYER_H/2;
        p->vx=(unit()-.5f)*(kind==2?280:140); p->vy=(unit()-.7f)*220;
        p->life=.3f+unit()*(kind==2?.65f:.25f); p->tint=kind;
    }
}
static unsigned int hash(int a,int b) {
    unsigned int x=(unsigned int)a*374761393u+(unsigned int)b*668265263u;
    x=(x^(x>>13))*1274126177u; return x^(x>>16);
}
static void crystal(int x,int y,int size,int bright) {
    for(int j=0;j<size;j++) {
        int half=j<size/2?j/2:(size-j)/2;
        if(half<1) half=1;
        if(bright) col(70,193,194); else col(71,65,126);
        box(x-half,y+j,half*2+1,1);
        col(bright?145:103,bright?239:101,bright?223:176);
        box(x-half,y+j,half,1);
        if(j<size/3) { col(190,225,226); box(x-1,y+j,2,1); }
    }
}
static void background(const Game *g) {
    paint(0,HUD_H,640,FIELD_H,18,23,45);
    int travel=(int)(g->scroll*.42f), offset=travel%64, row=travel/64;
    for(int j=0;j<9;j++) {
        int y=HUD_H+j*64-offset;
        for(int i=0;i<10;i++) {
            int x=i*64-8;
            unsigned int h=hash(i,row+j);
            col(24+(h%4),29+(h%4),54+(h%5)); box(x,y,63,63);
            col(31,36,65); box(x+2,y+2,57,2); box(x+3,y+5,2,49);
            if(h%3==0) { col(37,40,73); box(x+12,y+18,24,2); box(x+35,y+18,2,15); }
            if(h%5==0) {
                col(49,48,86); box(x+43,y+40,3,3); box(x+41,y+41,7,1);
                col(71,62,108); box(x+44,y+40,1,2);
            }
            if(h%11==0) { crystal(x+31,y+25,15,0); crystal(x+39,y+32,9,0); }
        }
    }
    /* Close rock walls scroll with the shaft. */
    int off=(int)g->scroll%32, base=(int)g->scroll/32;
    for(int j=0;j<16;j++) {
        int y=HUD_H+j*32-off;
        unsigned int h=hash(base+j,91);
        for(int side=0;side<2;side++) {
            int x=side?620:0;
            col(42,38,69); box(x,y,20,31);
            col(69,55,91); box(x+2,y+2,15,3); box(x+2,y+5,3,23);
            col(31,28,58); box(x+6,y+23,12,5);
            if((h>>(side*3))%4==0) {
                crystal(x+10,y+7,17,1);
            } else { col(91,72,111); box(x+7,y+8,6,2); }
        }
    }
}
static void platform(const Platform *p,int y) {
    int x=(int)p->x,w=(int)p->w;
    if(y<HUD_H-18 || y>480) return;
    if(p->type==SPIKES) {
        paint(x,y,w,12,112,44,75); paint(x+2,y+2,w-4,3,193,65,88);
        for(int a=2;a<w-5;a+=10) {
            col(255,108,113);
            for(int k=0;k<9;k++) box(x+a+4-k/2,y-9+k,k+1,1);
            col(255,183,145); box(x+a+4,y-8,2,3);
        }
        return;
    }
    int a=70,b=154,c=164;
    if(p->type==CRUMBLE) { a=177; b=118; c=65; }
    if(p->type==BELT) { a=126; b=92; c=184; }
    if(p->type==SPRING) { a=61; b=183; c=135; }
    paint(x-2,y+2,w+4,14,13,20,37);
    paint(x,y,w,13,a,b,c);
    paint(x+2,y+1,w-4,3,a+45>255?255:a+45,b+40>255?255:b+40,c+30>255?255:c+30);
    col(a*2/3,b*2/3,c*2/3); box(x+2,y+9,w-4,3);
    for(int i=9;i<w-4;i+=18) {
        col(a*2/3,b*2/3,c*2/3); box(x+i,y+5,2,4);
        col(183,211,199); box(x+i-3,y+5,2,2);
    }
    if(p->type==CRUMBLE) {
        col(83,50,48);
        for(int i=22;i<w-8;i+=34) { box(x+i,y+2,2,4); box(x+i-2,y+5,3,3); box(x+i,y+8,2,4); }
        if(p->timer>=0) { col(255,182,90); box(x,y+13,(int)(w*p->timer/.72f),2); }
    }
    if(p->type==BELT) {
        col(223,191,255);
        for(int i=12;i<w-8;i+=18) {
            int xx=p->dir>0?x+i:x+w-i;
            box(xx,y+4,3,2); box(xx+(p->dir>0?2:-2),y+6,3,2); box(xx,y+8,3,2);
        }
    }
    if(p->type==SPRING) {
        col(159,255,196);
        for(int i=9;i<w-4;i+=15) { box(x+i,y+4,8,2); box(x+i+3,y+6,3,4); }
    }
    /* The main-route marker points toward the next landing. */
    if(p->route) {
        int cx=x+w/2;
        col(255,226,151);
        if(p->guide==0) {
            for(int j=0;j<4;j++) box(cx-(3-j),y+4+j,2*(3-j)+1,1);
        } else {
            for(int j=0;j<5;j++) {
                int d=2-(j>2?j-2:2-j);
                box(cx+p->guide*d-2,y+4+j,3,1);
            }
        }
    }
}
static const char *miner[14]={
 "....HHHHH...","..HHLLLLHH..",".HLLHHHHHHH.","HHHHHHHHHHHH",
 "..HSSSFFH...","..HSEEFFH...","...SFFFFH...","...RRRRR....",
 "..RCCCRR....",".RRCCCRCC...","..RCCCRCC...","...CCCCT....",
 "...DDDD.....","..DDD.DDD..."
};
static void miner_draw(int x,int y,int facing,int blink) {
    if(blink && ((int)(clock_time*12)&1)) return;
    for(int j=0;j<14;j++) for(int i=0;i<12;i++) {
        switch(miner[j][i]) {
        case 'H': col(190,112,54); break;
        case 'L': col(255,218,113); break;
        case 'S': col(58,39,58); break;
        case 'F': col(242,170,113); break;
        case 'E': col(40,35,55); break;
        case 'R': col(235,83,110); break;
        case 'C': col(76,202,190); break;
        case 'T': col(115,240,212); break;
        case 'D': col(104,70,88); break;
        default: continue;
        }
        box(x+(facing<0?11-i:i)*2,y+j*2,2,2);
    }
}
static void ceiling(void) {
    paint(WALL,HUD_H,FIELD_W-WALL*2,4,75,54,91);
    col(143,88,130);
    for(int x=WALL;x<FIELD_W-WALL;x+=16)
        for(int j=0;j<13;j++) { int w=15-j; box(x+j/2,HUD_H+3+j,w,1); }
    col(227,122,151);
    for(int x=WALL+4;x<FIELD_W-WALL-4;x+=16) box(x,HUD_H+5,2,5);
}
static void hud(const Game *g) {
    paint(0,0,640,HUD_H,17,22,39); paint(0,30,640,2,68,56,94);
    char buf[32];
    col(138,146,181); text(12,9,2,"DEPTH");
    col(170,239,222); snprintf(buf,sizeof(buf),"%d",g->depth); text(80,9,2,buf);
    col(138,146,181); text(196,9,2,"LIFE");
    for(int i=0;i<MAX_LIFE;i++) {
        col(i<g->life?73:42,i<g->life?211:41,i<g->life?173:66);
        box(250+i*18,9,14,13);
        if(i<g->life) { col(151,242,213); box(252+i*18,10,10,2); }
    }
    col(138,146,181); text(386,9,2,"BEST");
    col(255,215,126); snprintf(buf,sizeof(buf),"%d",g->best); text(444,9,2,buf);
}
void visual_draw(const Game *g,const char *heading,const char *sub,
                 const char *const *items,int count,int selected,int facing) {
    col(15,19,36); SDL_RenderClear(r);
    SDL_Rect field={0,HUD_H,FIELD_W,FIELD_H}; SDL_RenderSetClipRect(r,&field);
    background(g);
    for(int i=0;i<g->count;i++) {
        const Platform *p=&g->platforms[i];
        platform(p,HUD_H+(int)(p->y-g->scroll));
    }
    ceiling();
    miner_draw((int)g->x-3,HUD_H+(int)(g->y-g->scroll)-26,facing,g->invuln>0);
    for(int i=0;i<100;i++) if(sparks[i].life>0) {
        if(sparks[i].tint==2) col(255,112,125);
        else if(sparks[i].tint==1) col(255,205,107);
        else col(108,221,200);
        box((int)sparks[i].x,(int)sparks[i].y,3,3);
    }
    if(g->fall_distance>=200 || g->fall_hits>0) {
        float next=FALL_SAFE+g->fall_hits*FALL_STEP;
        float start=g->fall_hits?next-FALL_STEP:200;
        float progress=(g->fall_distance-start)/(next-start);
        if(progress<0) progress=0;
        if(progress>1) progress=1;
        col(52,34,56); box(WALL,474,FIELD_W-2*WALL,6);
        if(g->fall_hits) col(255,94,113); else col(255,191,93);
        box(WALL,474,(int)((FIELD_W-2*WALL)*progress),6);
    }
    if(flash>0) {
        col(241,84,111); box(0,HUD_H,640,3); box(0,477,640,3);
        box(0,HUD_H,4,FIELD_H); box(636,HUD_H,4,FIELD_H);
    }
    SDL_RenderSetClipRect(r,NULL); hud(g);
    if(heading) {
        SDL_SetRenderDrawBlendMode(r,SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(r,10,12,27,200); box(0,0,640,480);
        SDL_SetRenderDrawBlendMode(r,SDL_BLENDMODE_NONE);
        paint(BM_PANEL_X,BM_PANEL_Y,BM_PANEL_W,BM_PANEL_H,79,65,114);
        paint(BM_PANEL_X+3,BM_PANEL_Y+3,BM_PANEL_W-6,BM_PANEL_H-6,24,25,48);
        paint(BM_PANEL_X+8,BM_PANEL_Y+8,BM_PANEL_W-16,2,92,76,134);
        col(143,234,213); text(BM_TITLE_X,BM_TITLE_Y,BM_TITLE_SCALE,heading);
        col(153,148,186); text(BM_SUB_X,BM_SUB_Y,BM_SUB_SCALE,sub);
        crystal(BM_PANEL_X+392,BM_TITLE_Y+8,30,1);
        crystal(BM_PANEL_X+404,BM_TITLE_Y+22,18,0);
        for(int i=0;i<count;i++) {
            int y=BM_ROW_Y(i);
            if(i==selected) {
                paint(BM_ROW_X,y,BM_ROW_W,BM_ROW_H,49,66,87);
                paint(BM_ROW_X,y,BM_ROW_BAR_W,BM_ROW_H,100,221,193);
                col(245,230,187);
            } else col(153,166,190);
            text(BM_ROW_TEXT_X,y+BM_ROW_TEXT_DY,BM_ROW_SCALE,items[i]);
        }
        paint(BM_LINE_X,BM_LINE_Y,BM_LINE_W,BM_LINE_H,64,57,93);
        col(153,148,186); text(BM_HINT_X,BM_HINT_Y,BM_HINT_SCALE,BM_HINT);
    }
    SDL_RenderPresent(r);
}
