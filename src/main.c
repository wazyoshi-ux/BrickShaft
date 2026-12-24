#define SDL_MAIN_HANDLED
#include <SDL.h>
#define BRICK_MENU_UNIT 2
#include "brick_menu.h"
#include "game.h"
#include "visual.h"
#include "audio.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

typedef enum { TITLE, PLAY, PAUSE, DYING, END, HELP } Screen;
static Screen screen=TITLE;
static Game game;
static int selected,running=1,difficulty=1,sound=1,music=1,bests[3],facing=1;
static const char *difficulties[]={"EASY","NORMAL","HARD"};
static char savepath[1024];
static SDL_Joystick *joy;
static int joy_x,hat_x,menu_axis;
static const double STEP=1.0/120.0;

static void load_save(void) {
    const char *dir=getenv("CRYSTAL_SAVE_DIR");
    if(!dir || !*dir) dir=".";
    snprintf(savepath,sizeof(savepath),"%s/crystal-descent-save.txt",dir);
    FILE *f=fopen(savepath,"r");
    if(f) {
        int d,s,m,a,b,c;
        if(fscanf(f,"%d %d %d %d %d %d",&d,&s,&m,&a,&b,&c)==6) {
            if(d>=0 && d<3) difficulty=d;
            sound=!!s; music=!!m;
            bests[0]=a>0?a:0; bests[1]=b>0?b:0; bests[2]=c>0?c:0;
        }
        fclose(f);
    }
}
static void save(void) {
    FILE *f=fopen(savepath,"w");
    if(!f) { fprintf(stderr,"Cannot save %s\n",savepath); return; }
    fprintf(f,"%d %d %d %d %d %d\n",difficulty,sound,music,bests[0],bests[1],bests[2]);
    fclose(f);
}
static void new_game(void) {
    game_reset(&game,SDL_GetTicks() ^ (uint32_t)time(NULL),bests[difficulty]);
    screen=PLAY; selected=0; facing=1; audio_play(S_START);
}
/* Unified menu: main action, sound, music, secondary actions, EXIT last. */
static int menu_count(void) {
    if(screen==TITLE || screen==PAUSE) return 6;
    return 5; /* END and HELP */
}
static void navigate(int dir) {
    if(screen==PLAY || screen==DYING || screen==HELP) return;
    selected=(selected+menu_count()+(dir<0?-1:1))%menu_count();
    audio_play(S_SELECT);
}
static void back(void) {
    if(screen==PLAY) { screen=PAUSE; selected=0; audio_play(S_SELECT); }
    else if(screen==PAUSE) { screen=PLAY; audio_play(S_SELECT); }
    else if(screen==END) { screen=TITLE; selected=0; audio_play(S_SELECT); }
    else if(screen==HELP) { screen=TITLE; selected=4; audio_play(S_SELECT); }
    else if(screen==TITLE) running=0; /* B leaves the game */
}
static void confirm(void) {
    if(screen==PLAY) { back(); return; }
    if(screen==DYING) return;
    if(screen==HELP) { back(); return; }
    if(selected==BM_SLOT_SOUND || selected==BM_SLOT_MUSIC) {
        if(selected==BM_SLOT_SOUND) sound=!sound; else music=!music;
        audio_settings(sound,music); save(); audio_play(S_SELECT); return;
    }
    if(selected==BM_EXIT_INDEX(menu_count())) { running=0; return; }
    if(screen==TITLE) {
        if(selected==BM_SLOT_MAIN) { new_game(); return; }
        if(selected==BM_SLOT_ALT) { difficulty=(difficulty+1)%3; game.best=bests[difficulty];
                                    save(); audio_play(S_SELECT); return; }
        if(selected==4) { screen=HELP; audio_play(S_SELECT); return; }
    } else if(screen==PAUSE) {
        if(selected==BM_SLOT_MAIN) { screen=PLAY; audio_play(S_SELECT); return; }
        if(selected==BM_SLOT_ALT) { new_game(); return; } /* RESTART */
        if(selected==4) { screen=TITLE; selected=0; audio_play(S_SELECT); return; }
    } else if(screen==END) {
        if(selected==BM_SLOT_MAIN) new_game();
        else if(selected==BM_SLOT_ALT) { screen=TITLE; selected=0; audio_play(S_SELECT); }
    }
}
static void draw(void) {
    if(screen==PLAY || screen==DYING) { visual_draw(&game,0,0,0,0,0,facing); return; }
    const char *items[BM_ROW_MAX],*heading,*sub;
    char diff[32];
    snprintf(diff,sizeof(diff),"DIFFICULTY %s",difficulties[difficulty]);
    if(screen==HELP) {
        const char *help[]={"MOVE LEFT OR RIGHT","DOWN TO DROP THROUGH","FOLLOW THE ARROWS","LONG FALLS HURT","B TO RETURN"};
        visual_draw(&game,"HOW TO PLAY","FIELD GUIDE",help,5,-1,facing); return;
    }
    items[BM_SLOT_SOUND]=sound?BM_LABEL_SOUND_ON:BM_LABEL_SOUND_OFF;
    items[BM_SLOT_MUSIC]=music?BM_LABEL_MUSIC_ON:BM_LABEL_MUSIC_OFF;
    if(screen==TITLE) {
        heading="CRYSTAL DESCENT"; sub="ARCADE SHAFT";
        items[BM_SLOT_MAIN]=BM_LABEL_START;
        items[BM_SLOT_ALT]=diff; items[4]="HOW TO PLAY"; items[5]=BM_LABEL_EXIT;
    } else if(screen==PAUSE) {
        heading="PAUSED"; sub="GAME MENU";
        items[BM_SLOT_MAIN]=BM_LABEL_RESUME;
        items[BM_SLOT_ALT]=BM_LABEL_RESTART; items[4]=BM_LABEL_TITLE; items[5]=BM_LABEL_EXIT;
    } else {
        heading="GAME OVER"; sub="LIFE DEPLETED";
        items[BM_SLOT_MAIN]=BM_LABEL_RETRY;
        items[BM_SLOT_ALT]=BM_LABEL_TITLE; items[4]=BM_LABEL_EXIT;
    }
    visual_draw(&game,heading,sub,items,menu_count(),selected,facing);
}
static void open_joy(int index) {
    if(!joy) joy=SDL_JoystickOpen(index);
    joy_x=hat_x=menu_axis=0;
}
static void down(void) {
    if(screen==PLAY) game_drop(&game);
    else navigate(1);
}
static void axis(int a,int v) {
    int sign=v< -BM_AXIS_THRESHOLD?-1:v>BM_AXIS_THRESHOLD?1:0;
    if(a==0) joy_x=sign;
    if(a==1) {
        if(sign && sign!=menu_axis) {
            if(sign>0) down();
            else navigate(-1);
        }
        menu_axis=sign;
    }
}
static void events(void) {
    SDL_Event e;
    while(SDL_PollEvent(&e)) {
        if(e.type==SDL_QUIT) running=0;
        if(e.type==SDL_KEYDOWN && !e.key.repeat) {
            switch(e.key.keysym.sym) {
            case SDLK_UP: case SDLK_w: navigate(-1); break;
            case SDLK_DOWN: case SDLK_s: down(); break;
            case SDLK_RETURN: case SDLK_SPACE: confirm(); break;
            case SDLK_ESCAPE: case SDLK_p: back(); break;
            case SDLK_q: running=0; break;
            default: break;
            }
        }
        if(e.type==SDL_JOYDEVICEADDED && !joy) open_joy(e.jdevice.which);
        if(e.type==SDL_JOYDEVICEREMOVED && joy && e.jdevice.which==SDL_JoystickInstanceID(joy)) {
            SDL_JoystickClose(joy); joy=0; joy_x=hat_x=menu_axis=0;
        }
        if(!joy) continue;
        SDL_JoystickID id=SDL_JoystickInstanceID(joy);
        if(e.type==SDL_JOYAXISMOTION && e.jaxis.which==id) axis(e.jaxis.axis,e.jaxis.value);
        if(e.type==SDL_JOYHATMOTION && e.jhat.which==id) {
            hat_x=(e.jhat.value&SDL_HAT_LEFT)?-1:(e.jhat.value&SDL_HAT_RIGHT)?1:0;
            if(e.jhat.value&SDL_HAT_UP) navigate(-1);
            else if(e.jhat.value&SDL_HAT_DOWN) down();
        }
        if(e.type==SDL_JOYBUTTONDOWN && e.jbutton.which==id) {
            /* Unified mapping: A / START confirm, B / SELECT / MENU back. */
            if(e.jbutton.button==BM_BTN_A || e.jbutton.button==BM_BTN_START) confirm();
            else if(e.jbutton.button==BM_BTN_B || e.jbutton.button==BM_BTN_SELECT ||
                    e.jbutton.button==BM_BTN_MENU) back();
        }
    }
}
static int direction(void) {
    const Uint8 *keys=SDL_GetKeyboardState(NULL);
    int k=(keys[SDL_SCANCODE_RIGHT]||keys[SDL_SCANCODE_D])-
          (keys[SDL_SCANCODE_LEFT]||keys[SDL_SCANCODE_A]);
    if(k) return k;
    return hat_x?hat_x:joy_x;
}
static void update_game(int input) {
    if(input) facing=input;
    int ev=game_step(&game,input,(float)STEP,difficulty);
    if(ev&EV_LAND) { audio_play(S_LAND); visual_burst(&game,0); }
    if(ev&EV_CRUMBLE) audio_play(S_BREAK);
    if(ev&EV_SPRING) { audio_play(S_SPRING); visual_burst(&game,1); }
    if(ev&EV_HURT) { audio_play(S_HURT); visual_burst(&game,2); }
    if(game.best>bests[difficulty]) { bests[difficulty]=game.best; save(); }
    if(ev&EV_DEAD) {
        screen=DYING; selected=0; visual_burst(&game,2); audio_play(S_CRASH);
    }
}
int main(int argc,char **argv) {
    int smoke=argc>1 && strcmp(argv[1],"--smoke-test")==0;
    load_save(); SDL_SetMainReady();
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY,"0");
    if(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_JOYSTICK|SDL_INIT_TIMER)<0) {
        fprintf(stderr,"SDL: %s\n",SDL_GetError()); return 1;
    }
    Uint32 flags=getenv("CRYSTAL_FULLSCREEN")?SDL_WINDOW_FULLSCREEN_DESKTOP:0;
    SDL_Window *win=SDL_CreateWindow("Crystal Descent",SDL_WINDOWPOS_CENTERED,
                                      SDL_WINDOWPOS_CENTERED,960,720,flags);
    if(!win) { fprintf(stderr,"Window: %s\n",SDL_GetError()); SDL_Quit(); return 1; }
    SDL_Renderer *r=SDL_CreateRenderer(win,-1,SDL_RENDERER_ACCELERATED|SDL_RENDERER_PRESENTVSYNC);
    if(!r) r=SDL_CreateRenderer(win,-1,SDL_RENDERER_SOFTWARE);
    if(!r) { fprintf(stderr,"Renderer: %s\n",SDL_GetError()); SDL_DestroyWindow(win); SDL_Quit(); return 1; }
    SDL_RenderSetLogicalSize(r,640,480); visual_init(r);
    audio_init(); audio_settings(sound,music);
    if(SDL_NumJoysticks()>0) open_joy(0);
    game_reset(&game,1,bests[difficulty]);
    Uint32 last=SDL_GetTicks(); double accum=0; int frames=0;
    while(running) {
        events();
        Uint32 now=SDL_GetTicks(); double dt=(Uint32)(now-last)/1000.0; last=now;
        if(dt>.1) dt=.1;
        visual_tick((float)dt);
        if(screen==DYING && !visual_active()) screen=END;
        if(screen==PLAY) {
            accum+=dt;
            while(accum>=STEP && screen==PLAY) { update_game(direction()); accum-=STEP; }
        } else accum=0;
        if(smoke) {
            if(frames==0) { confirm(); if(screen!=PLAY) return 2; }
            if(frames==1) { back(); if(screen!=PAUSE) return 2; confirm(); if(screen!=PLAY) return 2; }
            if(frames==2) {
                game.y=game.scroll+30; game.vy=0; game.life=2; game.invuln=0;
                update_game(0);
            }
            if(frames==3) { if(screen!=DYING) return 2; confirm(); back(); if(screen!=DYING) return 2; }
            if(frames>3 && screen==END) running=0;
            if(frames++>400) return 2;
        }
        draw(); SDL_Delay(8);
    }
    if(joy) SDL_JoystickClose(joy);
    audio_close(); SDL_DestroyRenderer(r); SDL_DestroyWindow(win); SDL_Quit();
    return 0;
}

