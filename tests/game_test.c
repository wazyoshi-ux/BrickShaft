#include "../src/game.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static void fixture(Game *g,PlatformType type) {
    game_reset(g,123,0);
    g->count=1;
    g->platforms[0]=(Platform){200,130,160,-1,0,1,1,0,type};
    g->last_y=10000; g->ground=-1;
    g->x=240; g->y=129.9f; g->vy=50; g->life=5;
}
/* Approach the launch point and drop toward the next main ledge.
   Exercise generation, camera following and collisions together. */
static void test_routes(void) {
    for(unsigned seed=1;seed<=100;seed++) for(int difficulty=0;difficulty<3;difficulty++) {
        Game g; game_reset(&g,seed,0);
        for(int tick=0;tick<100000 && g.depth<160 && !g.dead;tick++) {
            const Platform *target=0;
            for(int i=0;i<g.count;i++) {
                const Platform *p=&g.platforms[i];
                if(p->route && p->y>g.y+0.001f &&
                   (!target || p->y<target->y)) target=p;
            }
            const Platform *following=0;
            if(target) for(int i=0;i<g.count;i++) {
                const Platform *p=&g.platforms[i];
                if(p->route && p->y>target->y && (!following || p->y<following->y)) following=p;
            }
            float aim=target?target->x+target->w/2-PLAYER_W/2.0f:g.x;
            if(target && following) {
                aim=following->x+following->w/2-PLAYER_W/2.0f;
                if(aim<target->x+12) aim=target->x+12;
                if(aim>target->x+target->w-PLAYER_W-12) aim=target->x+target->w-PLAYER_W-12;
            }
            const Platform *ground=0;
            for(int i=0;i<g.count;i++)
                if(g.platforms[i].id==g.ground) ground=&g.platforms[i];
            if(ground && target) {
                float lo=ground->x+12,hi=ground->x+ground->w-PLAYER_W-12;
                if(aim<lo) aim=lo;
                if(aim>hi) aim=hi;
                if(aim-g.x<=3 && aim-g.x>= -3) {
                    game_drop(&g);
                    if(following) {
                        aim=following->x+following->w/2-PLAYER_W/2.0f;
                        if(aim<target->x+12) aim=target->x+12;
                        if(aim>target->x+target->w-PLAYER_W-12) aim=target->x+target->w-PLAYER_W-12;
                    } else aim=target->x+target->w/2-PLAYER_W/2.0f;
                }
            }
            float delta=aim-g.x;
            int input=delta>3?1:delta< -3?-1:0;
            int ev=game_step(&g,input,1.0f/120,difficulty);
            assert(!(ev&EV_HURT));
        }
        assert(!g.dead && g.depth>=160);
    }
}
int main(void) {
    Game a,b;
    game_reset(&a,42,20); game_reset(&b,42,20);
    assert(a.life==MAX_LIFE && a.depth==1 && a.best==20);
    assert(a.count==b.count && a.rng==b.rng);
    for(int i=0;i<a.count;i++) {
        assert(a.platforms[i].x==b.platforms[i].x);
        assert(a.platforms[i].y==b.platforms[i].y);
        assert(a.platforms[i].x>=WALL);
        assert(a.platforms[i].x+a.platforms[i].w<=FIELD_W-WALL);
    }
    assert(game_speed(&a,0)<game_speed(&a,1));
    assert(game_speed(&a,1)<game_speed(&a,2));
    a.depth=6; assert(game_speed(&a,0)==50);
    a.depth=7; assert(game_speed(&a,0)==56);
    a.depth=999; assert(game_speed(&a,2)==160);
    fixture(&a,STONE);
    assert(game_step(&a,0,1.0f/120,1)&EV_LAND);
    assert(a.life==6 && a.ground==0);
    fixture(&a,SPIKES);
    assert(game_step(&a,0,1.0f/120,1)&EV_HURT);
    assert(a.life==3 && a.vy<0);
    fixture(&a,SPRING);
    assert(game_step(&a,0,1.0f/120,1)&EV_SPRING);
    assert(a.vy<0);
    fixture(&a,CRUMBLE);
    assert(game_step(&a,0,1.0f/120,1)&EV_CRUMBLE);
    assert(a.platforms[0].timer>0);
    for(int i=0;i<100;i++) game_step(&a,0,1.0f/120,1);
    assert(a.count==0);
    fixture(&a,STONE); a.y=30; a.life=2;
    int ev=game_step(&a,0,1.0f/120,1);
    assert((ev&EV_HURT) && (ev&EV_DEAD) && a.reason==DEATH_LIFE);
    /* Long falls hurt at 320 and 480 even during spike invulnerability. */
    fixture(&a,STONE); a.y=500; a.vy=480; a.platforms[0].y=1000; a.invuln=10;
    for(int i=0;i<79;i++) {
        ev=game_step(&a,0,1.0f/120,1);
        assert(!(ev&(EV_HURT|EV_DEAD)));
        assert(a.y-a.scroll<=300.01f);
    }
    assert(a.life==5);
    ev=game_step(&a,0,1.0f/120,1); assert((ev&EV_HURT) && a.life==4);
    for(int i=0;i<40;i++) ev=game_step(&a,0,1.0f/120,1);
    assert((ev&EV_HURT) && a.life==3);
    for(int i=0;i<10;i++) game_step(&a,0,1.0f/120,1);
    assert(a.ground==0 && a.life==3 && a.fall_distance==0 && a.fall_hits==0);
    fixture(&a,STONE); a.life=1; a.fall_distance=319.95f;
    ev=game_step(&a,0,1.0f/120,1);
    assert((ev&EV_DEAD) && a.life==0);
    fixture(&a,STONE); a.y=500; a.vy=480; a.platforms[0].y=5000; a.life=2;
    for(int i=0;i<150 && !a.dead;i++) game_step(&a,0,1.0f/120,1);
    assert(a.dead && a.reason==DEATH_LIFE);
    fixture(&a,BELT); a.ground=0; float x=a.x;
    game_step(&a,0,1.0f/120,1); assert(a.x>x);
    fixture(&a,STONE); x=a.x;
    game_step(&a,-1,1.0f/120,1); assert(a.x<x);
    assert(game_step(&a,0,1,1)==EV_NONE);
    game_reset(&a,1,0); game_drop(&a);
    assert(a.ground== -1 && a.y>130 && a.vy>0);
    test_routes();
    puts("Game rules passed.");
    return 0;
}
