#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../music_control.h"
#include "../music_stream.h"
#include <stdint.h>
/* SOUNDTRACK stub: the chosen bank per song (0 = none chosen) */
static uint8_t chosen_bank[0x33];static int sw_fail;static char variant[16];static int missing_variant;
static uint16_t chosen_ptr[0x33];
int dcrsdk_soundtrack_place(uint8_t i,uint8_t *b,uint16_t *p){if(i>=0x33||!chosen_bank[i])return 0;*b=chosen_bank[i];*p=chosen_ptr[i];return 1;}
int s3k_platform_music_playing(int *playing);
const char *s3k_asset_root="/cd";
static unsigned playing,id,tempo,pos,finished,paused,vol,opens,switches,fading,faded;static uint64_t now;
static unsigned ends_within_asked;   /* TONGARA-EXTRAS: the stream in the 1-up's last frames */
#if S3K_MUSIC_ONE_UP_LEAD
int s3k_music_stream_ends_within(unsigned frames) {return frames==S3K_MUSIC_ONE_UP_LEAD&&ends_within_asked;}
#endif
static unsigned fade_ins,fade_in_on,faded_in_opens;   /* TONGARA-EXTRAS: fades in asked for, and songs opened under one */
int fs_open(const char *p,int mode) {(void)p;(void)mode;return 1;}
int fs_close(int f) {(void)f;return 0;}
uint64_t timer_us_gettime64(void) {return now;}
int s3k_music_stream_open_at(const char *p,uint32_t sample) {
    variant[0]=0;
    if(sscanf(p,"/cd/music/%x-%15[a-z0-9]-%x.s3p",&id,variant,&tempo)!=3){variant[0]=0;sscanf(p,"/cd/music/%x-%x.s3p",&id,&tempo);}
    if(variant[0]&&missing_variant)return 0;
    opens++;pos=sample;finished=0;faded_in_opens+=fade_in_on;
    if(id==0x32) {playing=0;return 0;}playing=1;return 1;
}
int s3k_music_stream_switch(const char *p) {switches++;return s3k_music_stream_open_at(p,pos);}
void s3k_music_stream_stop(void) {playing=0;fading=faded=0;}
void s3k_music_stream_fade(void) {fading=1;}
int s3k_music_stream_faded(void) {return fading&&faded;}
void s3k_music_stream_volume(unsigned v) {vol=v;}
void s3k_music_stream_pause(int p) {paused=p;}
void s3k_music_stream_poll(void) {}
int s3k_music_stream_finished(void) {return finished;}
int s3k_music_stream_notes_over(void) {return finished;}   /* TONGARA-EXTRAS */
#if S3K_MUSIC_FADE_IN
void s3k_music_stream_fade_in(int on) {fade_ins+=on!=0;fade_in_on=on!=0;}
#endif
uint32_t s3k_music_stream_position(void) {return pos;}
static unsigned pos2;   /* a second part's place */
int s3k_music_stream_open_place(const char *p,const S3kMusicPlace *place) {pos2=place?place->sample[1]:0;return s3k_music_stream_open_at(p,place?place->sample[0]:0);}
void s3k_music_stream_place(S3kMusicPlace *place) {memset(place,0,sizeof *place);place->sample[0]=pos;place->sample[1]=pos2;}
int main(void) {
    uint8_t z[8192]={0};z[0x1c0a]=1;z[0x1c0b]=0x33;
    assert(!s3k_music_control_frame(z));assert(id==1&&playing&&z[0x1c0a]==0&&z[0x1c0b]==0x33);
    assert(s3k_music_control_take_reset());assert(!s3k_music_control_take_reset());
    z[0x1c0b]=0;z[0x1c10]=1;s3k_music_control_frame(z);assert(paused);
    z[0x1c10]=128;s3k_music_control_frame(z);assert(!paused);z[0x1c10]=0;
    pos=12345;pos2=777;z[0x1c0a]=0x2a;s3k_music_control_frame(z);assert(id==0x2a);
    assert(!s3k_music_control_take_reset());finished=1;s3k_music_control_frame(z);assert(id==1&&pos==12345&&pos2==777&&playing);
    assert(fade_ins==(S3K_MUSIC_FADE_IN?1u:0u)&&faded_in_opens==fade_ins&&!fade_in_on);   /* TONGARA-EXTRAS: the song fades back in, and only it */
    z[0x1c08]=8;s3k_music_control_frame(z);assert(tempo==8&&switches==1);
    z[0x1c08]=0;s3k_music_control_frame(z);assert(tempo==0&&switches==2);
    z[0x1c08]=8;s3k_music_control_frame(z);pos=4567;
    z[0x1c0a]=0x2a;s3k_music_control_frame(z);assert(tempo==0);
    z[0x1c08]=0;finished=1;s3k_music_control_frame(z);assert(id==1&&tempo==8&&z[0x1c08]==8&&pos==4567);
    s3k_music_control_frame(z);assert(tempo==8);
    z[0x1c08]=8;s3k_music_control_frame(z);assert(tempo==8);
    z[0x1c0a]=0x09;s3k_music_control_frame(z);assert(id==0x09&&tempo==0&&!z[0x1c08]);
    z[0x1c0a]=0x01;s3k_music_control_frame(z);assert(id==0x01&&tempo==0&&!z[0x1c08]);
#if S3K_MUSIC_ONE_UP_LEAD
    /* TONGARA-EXTRAS: in the 1-up's last quiet the song it stopped opens again, before the file's end;
       an ordinary song in its last frames plays on */
    pos=2222;z[0x1c0a]=0x2a;s3k_music_control_frame(z);assert(id==0x2a);
    ends_within_asked=1;s3k_music_control_frame(z);assert(id==1&&pos==2222&&playing);
    s3k_music_control_frame(z);assert(id==1&&playing);ends_within_asked=0;
#endif
    z[0x1c0a]=0x2f;s3k_music_control_frame(z);assert(playing);
    z[0x1c0b]=0xaf;z[0x1c0a]=0xe1;s3k_music_control_frame(z);assert(playing&&fading&&z[0x1c0b]==0xaf);   /* the menu song fades too */
    faded=1;s3k_music_control_frame(z);assert(!playing);
    z[0x1c0b]=0;z[0x1c0a]=1;s3k_music_control_frame(z);
    z[0x1c0a]=0xe1;s3k_music_control_frame(z);assert(playing&&fading);
    z[0x1c08]=8;s3k_music_control_frame(z);assert(tempo==8&&fading&&playing);   /* a tempo switch keeps the fade */
    faded=1;s3k_music_control_frame(z);assert(!playing);z[0x1c08]=0;
    (void)s3k_music_control_take_reset();
    z[0x1c0a]=0x32;assert(s3k_music_control_frame(z)==1&&z[0x1c0a]==0x32&&s3k_music_control_take_reset());
    z[0x1c0a]=2;assert(!s3k_music_control_frame(z)&&z[0x1c0a]==0&&s3k_music_control_take_reset());
    z[0x1c0a]=0xe2;s3k_music_control_frame(z);assert(!playing&&z[0x1c0a]==0xe2);
    printf("music controls: switching, live SFX mailboxes, pause/resume, 1-up restore, tempo, fade, fallback OK\n");
    /* SOUNDTRACK variants */
    memset(z,0,sizeof z);playing=0;
    chosen_bank[0x1f - 1]=0x5b;z[0x1c0a]=0x1f;s3k_music_control_frame(z);assert(id==0x1f&&!strcmp(variant,"s3"));
    chosen_bank[0x26 - 1]=0x5b;z[0x1c0a]=0x26;s3k_music_control_frame(z);assert(id==0x26&&!variant[0]);   /* $26's own = Sonic 3 credits */
    chosen_bank[0x26 - 1]=0x81;z[0x1c0a]=0x26;s3k_music_control_frame(z);assert(id==0x26&&!strcmp(variant,"0517"));
    chosen_bank[0x26 - 1]=0x80;z[0x1c0a]=0x26;s3k_music_control_frame(z);assert(!strcmp(variant,"1103"));
    chosen_bank[0x26 - 1]=0x82;z[0x1c0a]=0x26;s3k_music_control_frame(z);assert(!strcmp(variant,"0525"));
    chosen_bank[0x2c - 1]=0x1c;z[0x1c0a]=0x2c;s3k_music_control_frame(z);assert(id==0x2c&&!variant[0]); /* S&K's own bank */
    /* a 1-up over a Sonic 3 version comes back to that version */
    chosen_bank[0x2e - 1]=0x58;z[0x1c0a]=0x2e;s3k_music_control_frame(z);assert(!strcmp(variant,"s3"));
    z[0x1c0a]=0x2a;s3k_music_control_frame(z);assert(id==0x2a&&!variant[0]);
    finished=1;s3k_music_control_frame(z);assert(id==0x2e&&!strcmp(variant,"s3"));
    /* no asset for the chosen version: the game's own */
    missing_variant=1;z[0x1c0a]=0x1f;s3k_music_control_frame(z);assert(id==0x1f&&!variant[0]&&playing);missing_variant=0;
    puts("music control: SOUNDTRACK variants OK");
    return 0;
}
