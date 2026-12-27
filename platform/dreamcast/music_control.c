#include "asset_root.h"
/* Translate existing game mailboxes into AICA music requests. SFX stay live. */
#include <kos.h>
#include <stdio.h>
#include "music_stream.h"
#include "music_control.h"
#include "fall_sound.h"   /* TONGARA-EXTRAS */
static unsigned requested_id,current_id,current_tempo,saved_id,saved_tempo,reset_driver,software;
static S3kMusicPlace saved_place;   /* every part's place in the song the 1-up stopped */
static unsigned fade,paused,volume=255;
static uint8_t *mailbox;
/* TONGARA-EXTRAS: a song whose file could not be found on the disc this time: looked for again until it is, or another
   song or a stop is asked for */
static unsigned owed_id,owed_tempo,owed_placed,owed_frames;static S3kMusicPlace owed_place;
/* DCRSDK Edition SOUNDTRACK (src/dcrsdk_soundtrack.c): each chosen version of a song is
   read from one table, dcrsdk_soundtrack_place(), by its bank. Sonic 3's versions (banks
   $58-$5B) have their own assets, <id>-s3-<tempo>.s3p; song $26's slot also carries the three
   songs from outside the ROM (banks $80-$82), <id>-1103/-0517/-0525-<tempo>.s3p. A chosen
   version with no asset plays the game's own (<id>-<tempo>.s3p). Song $26's own entry is
   Sonic 3's credits, which is already 26-<tempo>.s3p. */
#include "s3k.h"
#include "dcrsdk_extras.h"
static const char *variant,*saved_variant;
static unsigned asset_id,saved_asset_id;   /* the song whose asset plays (another song's own version can be chosen) */
/* A choice that points one song at another S&K song's own place plays that song's asset: TITLE MUSIC's BLUE
   SPHERE is S&K's continue song ($28) through the title's entry. */
static const struct {uint8_t bank;uint16_t pointer;uint8_t song;} own_places[]={{0x1cu,0xdfa6u,0x28u}};
static const char *variant_of(unsigned id) {
    asset_id=id;
#if S3K_TONGARA_EXTRAS && DCRSDK_SOUNDTRACK
    uint8_t bank;uint16_t pointer;
    if(id<1||id>0x33||!dcrsdk_soundtrack_place((uint8_t)(id-1u),&bank,&pointer)) return 0;
    for(unsigned i=0;i<sizeof own_places/sizeof own_places[0];i++)
        if(own_places[i].bank==bank&&own_places[i].pointer==pointer&&own_places[i].song!=id){asset_id=own_places[i].song;return 0;}
    if(bank==0x80u) return "1103";
    if(bank==0x81u) return "0517";
    if(bank==0x82u) return "0525";
    if(bank==0x8cu) return "credits";   /* the CREDITS screen's song: 26-credits-<tempo>.s3p */
    if(bank>=0x83u&&bank<=0x8bu) return "1103";   /* the 1103 prototype's zone, theme, menu and Super songs: <id>-1103-<tempo>.s3p */
    if(id!=0x26&&bank>=0x58u&&bank<=0x5bu) return "s3";
#else
    (void)id;
#endif
    return 0;
}
static void asset_path(char path[96],unsigned id,unsigned tempo) {
    if(id==current_id||id==requested_id)id=asset_id;
    if(variant) snprintf(path,96,"%s/music/%02x-%s-%02x.s3p",s3k_asset_root,id,variant,tempo);
    else snprintf(path,96,"%s/music/%02x-%02x.s3p",s3k_asset_root,id,tempo);
}
static int begin(unsigned id,unsigned tempo,const S3kMusicPlace *place,int map) {
    char path[96];asset_path(path,id,tempo);
    int ok=map?s3k_music_stream_switch(path):s3k_music_stream_open_place(path,place);
    if(!ok&&tempo) {asset_path(path,id,0);ok=s3k_music_stream_open_place(path,place);tempo=0;}
    if(!ok) {dbgio_printf("S3K-C music: asset missing/invalid %02x/%02x; software fallback\n",id,tempo);software=1;reset_driver=1;current_id=0;
        owed_id=id;owed_tempo=tempo;owed_placed=place!=NULL;if(place&&place!=&owed_place) owed_place=*place;owed_frames=15;return 0;}
    owed_id=0;
    if(software) reset_driver=1;
    software=0;current_id=id;current_tempo=tempo;volume=255;
    if(!map)fade=0;   /* a tempo switch keeps a fade going */
    s3k_music_stream_volume(volume);if(paused)s3k_music_stream_pause(1);return 1;
}
static int request(unsigned id) {
    if(id==0xe1) {
        owed_id=0;
        /* The stream fades as the game's driver does, and keeps time while the
           game is busy, so the menu song also fades through the save's wait. */
        /* Asked for again in a fade (a demo's end, then the title screen), it goes on from where it is. */
        if(!software&&current_id&&!fade) {fade=1;s3k_music_stream_fade();}
        return !software;
    }
    if(id==0xe0||id==0xe2||(id>=0xe6&&id!=0xff)) {
        s3k_fall_sound_stop();   /* TONGARA-EXTRAS */
        owed_id=0;s3k_music_stream_stop();current_id=saved_id=0;fade=0;software=0;mailbox[0x1c08]=0;mailbox[0x1c2f]=0;return 0; /* also stop live effects */
    }
    if(!((id>0&&id<0x33)||id==0xdc||id==0xff)) return 0;
    s3k_fall_sound_stop();   /* TONGARA-EXTRAS */
    if(id==0x2a&&current_id&&current_id!=0x2a) {
        saved_id=current_id;saved_variant=variant;saved_asset_id=asset_id;saved_tempo=current_tempo;mailbox[0x1c2e]=(uint8_t)saved_tempo;s3k_music_stream_place(&saved_place);
    } else if(id!=0x2a) saved_id=0;
    /* Ordinary zPlayMusic calls zStopAllSound, clearing speed-up. 1-up is
       the exception: it saves/restores the interrupted song's tempo. */
    if(id!=0x2a) {mailbox[0x1c08]=0;mailbox[0x1c2f]=0;}
    requested_id=id;variant=variant_of(id);
    int ok=begin(id,0,NULL,0);
    if(!ok&&(variant||asset_id!=id)) {variant=0;asset_id=id;ok=begin(id,0,NULL,0);}   /* no asset for the chosen version: the game's own */
    /* Native zPlayMusic calls zStopAllSound before an ordinary song. The
       sampled path consumes that request, so explicitly reset the live SFX
       sequencer/chips too. The interrupting 1-up preserves its saved context. */
#if DCRSDK_CREDITS_SCREEN
    if(ok&&dcrsdk_song_over_effects)return ok;   /* TONGARA-EXTRAS: CREDITS: the first menu's warp plays on */
#endif
    if(ok&&id!=0x2a)reset_driver=1;
    return ok;
}
/* For src/dcrsdk_soundtrack.c's All Clear wait: 1 = answered (the stream owns the music), 0 = the software
   driver plays it (asset missing), so the game reads the driver's tracks itself. */
int s3k_platform_music_playing(int *playing) {
    if(software) return 0;
    *playing=current_id!=0;return 1;
}
/* TONGARA-EXTRAS: the same, but a song that plays once is over at its last note, not at the end of its
   file's quiet (src/dcrsdk_timing.c: a title lasts as long as its song, as on the console). */
int s3k_platform_music_notes_playing(int *playing) {
    if(software) return 0;
    *playing=current_id!=0&&!s3k_music_stream_notes_over();return 1;
}
#if S3K_TONGARA_EXTRAS && DCRSDK_SPLASH_SCREEN
/* TONGARA-EXTRAS: the splash screen's sound (src/dcrsdk_splash_sound.c): no song is asked for until it is over */
void s3k_platform_splash_sound(int on) {
    char path[96];
    if(!on) {if(s3k_music_stream_playing()) s3k_music_stream_fade();return;}
    snprintf(path,sizeof path,"%s/music/splash.s3p",s3k_asset_root);
    if(s3k_music_stream_open(path)) s3k_music_stream_volume(255);
}
/* TONGARA-EXTRAS: the Death Egg's fall and landing (src/sk_title.c), in place of the level's song */
int s3k_platform_fall_sound(int on) {
    char path[96];
    if(!on) {if(!s3k_fall_sound_fade()&&s3k_music_stream_playing()) s3k_music_stream_fade();return 1;}
    snprintf(path,sizeof path,"%s/music/fall.s3p",s3k_asset_root);
    if(on==2) return s3k_fall_sound_prepare(path);   /* the level's song is about to fade: that goes on under it */
    if(s3k_fall_sound_start()) return 1;
    s3k_music_stream_stop();current_id=saved_id=0;fade=0;
    if(!s3k_music_stream_open(path)) return 0;
    s3k_music_stream_volume(255);return 1;
}
#endif
void s3k_music_control_reset(void) {
    s3k_fall_sound_stop();   /* TONGARA-EXTRAS */
    s3k_music_stream_pause(0);s3k_music_stream_stop();
    requested_id=current_id=current_tempo=saved_id=saved_tempo=reset_driver=software=owed_id=0;
    fade=paused=0;volume=255;variant=saved_variant=0;asset_id=saved_asset_id=0;
}
int s3k_music_control_take_reset(void) {unsigned r=reset_driver;reset_driver=0;return (int)r;}
int s3k_music_control_frame(uint8_t *z80) {
    mailbox=z80;
    unsigned pause=z80[0x1c10];
    if(pause==1&&!paused) {paused=1;s3k_music_stream_pause(1);}
    if((pause&128u)&&paused) {paused=0;s3k_music_stream_pause(0);}
    /* Mailbox order matches the original three-entry sound queue. */
    for(unsigned i=0;i<3;i++) {
        unsigned id=z80[0x1c0a+i];if(id&&request(id)) z80[0x1c0a+i]=0;
    }
    if(owed_id&&!paused&&!--owed_frames) begin(owed_id,owed_tempo,owed_placed?&owed_place:NULL,0);   /* TONGARA-EXTRAS */
    unsigned tempo=z80[0x1c08];
    if(!software&&current_id&&current_id!=0x2a&&current_id!=0xff&&tempo!=current_tempo) {
        char path[96];asset_path(path,current_id,tempo);
        /* Only switch if a matching generated tempo variant exists. */
        if(s3k_music_stream_there(path)) begin(current_id,tempo,NULL,1);   /* TONGARA-EXTRAS: (was an open and a close) */
        else {dbgio_printf("S3K-C music: tempo variant %02x/%02x unavailable\n",current_id,tempo);current_tempo=tempo;}
    }
    if(fade&&current_id&&s3k_music_stream_faded()) {s3k_music_stream_stop();current_id=0;fade=0;}
#if S3K_MUSIC_ONE_UP_LEAD   /* TONGARA-EXTRAS: the song the 1-up stopped opens again in the 1-up's last quiet */
    if(current_id&&!paused&&(s3k_music_stream_finished()||(current_id==0x2a&&saved_id&&s3k_music_stream_ends_within(S3K_MUSIC_ONE_UP_LEAD)))) {
#else
    if(current_id&&!paused&&s3k_music_stream_finished()) {
#endif
        s3k_music_stream_stop();current_id=0;
#if S3K_MUSIC_FADE_IN
        if(saved_id) {unsigned id=saved_id;saved_id=0;variant=saved_variant;asset_id=saved_asset_id;requested_id=id;z80[0x1c08]=(uint8_t)saved_tempo;s3k_music_stream_fade_in(1);begin(id,saved_tempo,&saved_place,0);s3k_music_stream_fade_in(0);}   /* TONGARA-EXTRAS: it fades back in */
#else
        if(saved_id) {unsigned id=saved_id;saved_id=0;variant=saved_variant;asset_id=saved_asset_id;requested_id=id;z80[0x1c08]=(uint8_t)saved_tempo;begin(id,saved_tempo,&saved_place,0);}
#endif
    }
    s3k_fall_sound_frame();   /* TONGARA-EXTRAS */
    s3k_music_stream_poll();return (int)software;
}
