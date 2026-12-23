#ifndef CRYSTAL_GAME_H
#define CRYSTAL_GAME_H
#include <stdint.h>
#define FIELD_W 640
#define FIELD_H 448
#define WALL 20
#define PLAYER_W 18
#define PLAYER_H 24
#define MAX_PLATFORMS 48
#define MAX_LIFE 6
#define CEILING 18
#define FALL_SAFE 320
#define FALL_STEP 160

typedef enum { STONE, SPIKES, CRUMBLE, BELT, SPRING } PlatformType;
typedef struct {
    float x,y,w,timer;
    int id,dir,route,guide;
    PlatformType type;
} Platform;
typedef struct {
    float x,y,vy,scroll,invuln,elapsed,deepest,fall_distance;
    int life,depth,best,ground,dead,reason,fall_hits;
    Platform platforms[MAX_PLATFORMS];
    int count,next_id,last_route,pattern,pattern_left,drift;
    float last_y,last_center,last_width;
    uint32_t rng;
} Game;
enum { EV_NONE=0, EV_LAND=1, EV_HURT=2, EV_SPRING=4, EV_CRUMBLE=8, EV_DEPTH=16, EV_DEAD=32 };
enum { DEATH_NONE, DEATH_LIFE };
void game_reset(Game *g,uint32_t seed,int best);
/* input is -1, 0 or 1. Call with a fixed step of 1/120 second. */
int game_step(Game *g,int input,float dt,int difficulty);
/* Drop through the platform currently under the player. */
void game_drop(Game *g);
float game_speed(const Game *g,int difficulty);
#endif
