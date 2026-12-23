#ifndef CRYSTAL_VISUAL_H
#define CRYSTAL_VISUAL_H
#include <SDL.h>
#include "game.h"
#define HUD_H 32
void visual_init(SDL_Renderer *r);
void visual_tick(float dt);
void visual_burst(const Game *g,int kind);
int visual_active(void);
void visual_draw(const Game *g,const char *heading,const char *sub,
                 const char *const *items,int count,int selected,int facing);
#endif
