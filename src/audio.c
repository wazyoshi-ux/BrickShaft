#include "audio.h"
#include <SDL.h>
#include <stdio.h>
#include <string.h>

typedef struct { Uint8 *data; Uint32 bytes; } Clip;
typedef struct { int clip; Uint32 pos; } Voice;
static Clip clips[8];
static Voice voices[4];
static SDL_AudioDeviceID device;
static int effects_on=1,music_on=1,next_voice;
static const char *names[]={"select","land","hurt","spring","break","crash","start","music"};

static void mix(void *unused,Uint8 *stream,int len) {
    (void)unused;
    static Uint32 music_pos;
    Sint16 *out=(Sint16 *)stream;
    memset(stream,0,(size_t)len);
    for(int i=0;i<len/2;i++) {
        int value=0;
        if(music_on && clips[7].bytes) {
            value=((const Sint16 *)clips[7].data)[music_pos/2]*45/100;
            music_pos+=2; if(music_pos>=clips[7].bytes) music_pos=0;
        }
        if(effects_on) for(int j=0;j<4;j++) {
            Voice *v=&voices[j];
            if(v->clip<0) continue;
            Clip *c=&clips[v->clip];
            if(v->pos+2>c->bytes) { v->clip=-1; continue; }
            value+=((const Sint16 *)c->data)[v->pos/2]*80/100;
            v->pos+=2;
        }
        if(value>32767) value=32767;
        if(value< -32768) value= -32768;
        out[i]=(Sint16)value;
    }
}
static void load_clip(int index) {
    char path[128]; snprintf(path,sizeof(path),"assets/sounds/%s.wav",names[index]);
    SDL_AudioSpec src; Uint8 *data=0; Uint32 bytes=0;
    if(!SDL_LoadWAV(path,&src,&data,&bytes)) {
        fprintf(stderr,"Audio %s: %s\n",path,SDL_GetError()); return;
    }
    SDL_AudioCVT cvt;
    if(SDL_BuildAudioCVT(&cvt,src.format,src.channels,src.freq,AUDIO_S16SYS,1,22050)<0) {
        SDL_FreeWAV(data); return;
    }
    cvt.len=(int)bytes;
    cvt.buf=SDL_malloc((size_t)bytes*(size_t)cvt.len_mult);
    if(!cvt.buf) { SDL_FreeWAV(data); return; }
    memcpy(cvt.buf,data,bytes); SDL_FreeWAV(data);
    if(SDL_ConvertAudio(&cvt)<0) { SDL_free(cvt.buf); return; }
    clips[index].data=cvt.buf; clips[index].bytes=(Uint32)cvt.len_cvt & ~1u;
}
void audio_init(void) {
    for(int i=0;i<4;i++) voices[i].clip=-1;
    if(SDL_InitSubSystem(SDL_INIT_AUDIO)<0) return;
    SDL_AudioSpec want; SDL_zero(want);
    want.freq=22050; want.format=AUDIO_S16SYS; want.channels=1; want.samples=512; want.callback=mix;
    device=SDL_OpenAudioDevice(NULL,0,&want,NULL,0);
    if(!device) { fprintf(stderr,"Audio device: %s\n",SDL_GetError()); return; }
    for(int i=0;i<8;i++) load_clip(i);
    SDL_PauseAudioDevice(device,0);
}
void audio_settings(int s,int m) {
    if(device) SDL_LockAudioDevice(device);
    effects_on=!!s; music_on=!!m;
    if(!effects_on) for(int i=0;i<4;i++) voices[i].clip=-1;
    if(device) SDL_UnlockAudioDevice(device);
}
void audio_play(Sound sound) {
    if(!device || sound<0 || sound>S_START) return;
    SDL_LockAudioDevice(device);
    if(effects_on && clips[sound].bytes) {
        Voice *v=&voices[next_voice]; next_voice=(next_voice+1)%4;
        v->clip=sound; v->pos=0;
    }
    SDL_UnlockAudioDevice(device);
}
void audio_close(void) {
    if(device) { SDL_CloseAudioDevice(device); device=0; }
    for(int i=0;i<8;i++) { SDL_free(clips[i].data); clips[i].data=NULL; clips[i].bytes=0; }
}
