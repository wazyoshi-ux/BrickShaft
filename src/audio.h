#ifndef CRYSTAL_AUDIO_H
#define CRYSTAL_AUDIO_H
typedef enum { S_SELECT, S_LAND, S_HURT, S_SPRING, S_BREAK, S_CRASH, S_START } Sound;
void audio_init(void);
void audio_settings(int sound_on,int music_on);
void audio_play(Sound sound);
void audio_close(void);
#endif
