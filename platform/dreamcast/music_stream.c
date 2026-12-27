/* ROM-derived stereo PCM16 music, read ahead off-disc by a KOS worker.
 * The 512 KiB ring is bounded regardless of song length. Only the worker reads
 * the disc; the AICA callback copies ready samples and never blocks on I/O.
 * Intro [0,loop_start) is played once; [loop_start,loop_end) repeats exactly.
 * A song in parts (music_format.h) has each part read, decoded and looped on
 * its own, and the parts added together into the ring as they play. A part
 * that holds one pass for many (music_format.h) plays it that many times, at
 * each pass's own gain, then the rest of the part; its places count the song
 * as it plays. A part of one channel plays in each speaker at its own level.
 * A tempo switch keeps the AICA stream running: the worker readies the other
 * tempo's file while the ring plays on, then cuts over at the sample it has
 * reached, with no stop, prefill and restart, so no gap at the join. The cut is
 * an AICA buffer ahead of what has been played, so the old tempo covers the
 * first read of the new file. */
#include <kos.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include "music_stream.h"
#include "music_adpcm.h"
#ifdef _arch_dreamcast
#include "dcrsdk_extras.h"   /* (DC_SFX_WORKER) */
#endif
#include "stream_direct.h"   /* TONGARA-EXTRAS: the samples to the AICA in order (KallistiOS's split swaps each pair) */
#if S3K_MUSIC_CLOCK   /* TONGARA-EXTRAS: a tempo switch lands on the tick heard (music_format.h) */
#define MAP_PLACE(a,b,p) s3k_music_map_clock(&(a)->info,&(a)->clock,&(b)->info,&(b)->clock,p)
#else
#define MAP_PLACE(a,b,p) s3k_music_map(&(a)->info,&(b)->info,p)
#endif
#define RING_BYTES (512u*1024u)
#define CACHE_BYTES (32u*1024u)       /* each part's read from the disc: a second of song */
#define STREAM_BYTES 16384u
#define PARTS S3K_MUSIC_PARTS
static uint8_t ring[RING_BYTES] __attribute__((aligned(32)));
static uint8_t output[STREAM_BYTES*2u] __attribute__((aligned(32)));
/* A stretch of a part laid out as a song (its header, samples, checkpoints and loop join). */
typedef struct {S3kMusicInfo info;uint32_t at,seeds;int first_bias[2],last_bias[2];unsigned seam_width;} Segment;
/* A part as the file gives it: info is the part as it plays; seg[1] is the rest after the
   repeated pass, when there is one (passes, gain: music_format.h); level: each speaker's. */
typedef struct {S3kMusicInfo info;Segment seg[2];uint32_t passes,gain[S3K_MUSIC_PASSES],level[2];
#if S3K_MUSIC_CLOCK
                S3kMusicClock clock;   /* TONGARA-EXTRAS: its ticks, for a tempo switch */
#endif
} PartInfo;
typedef struct {unsigned parts;PartInfo part[PARTS];} Song;
/* A part as the worker reads it: its disc read, its checkpoint page and its decoded block. */
typedef struct {
    uint8_t cache[CACHE_BYTES];
    uint8_t seed_page[2048];
    int16_t decoded[S3K_MUSIC_BLOCK*2u];
    unsigned source;                          /* the next sample to put in the ring, as the part plays */
    unsigned segment,offset,gain;             /* where that sample is read: its stretch, sample, gain */
    unsigned factor[2];                       /* each speaker's level at that gain; 65536 as recorded */
    unsigned cache_segment,cache_first,cache_blocks,decoded_block,seed_first;
} Part;
static Part part[PARTS] __attribute__((aligned(32)));
static uint8_t scratch[S3K_MUSIC_BLOCK] __attribute__((aligned(32)));
static int16_t scratch_decoded[S3K_MUSIC_BLOCK*2u] __attribute__((aligned(32)));
static snd_stream_hnd_t hnd=SND_STREAM_INVALID;
static file_t fd=FILEHND_INVALID;
static kthread_t *worker;
static volatile unsigned quitting,read_pos,write_pos,io_error,running;
static mutex_t stream_lock=MUTEX_INITIALIZER;
static unsigned initial[PARTS],paused,volume=255;
static volatile unsigned underruns,total_underruns;
static uint64_t began;
static Song song;
static char current_path[160];
static unsigned decoded_blocks;
static uint64_t decode_us;
#define SWITCH_LEAD STREAM_BYTES
static unsigned played[PARTS];               /* each part's sample at read_pos */
static Song before;                           /* the song before a cut not yet reached */
static unsigned cut_pending,cut_pos,cut_from[PARTS],cut_sample[PARTS];   /* the cut: ring byte, samples before and after */
static char switch_path[160];
/* The game's fade out (zDoMusicFadeOut): every 6 driver frames the music drops
 * 0.75 dB, and the 40th step stops it, 4 seconds in all. It runs here, on the
 * samples handed to the AICA, so it keeps time while the game is busy (a VMU
 * save). The Mega Drive also stops its drums and PSG at once; in a recording
 * they can't be told apart, so they fade with the rest. */
#define FADE_STEPS 40u
static const uint16_t fade_gain[FADE_STEPS]={32768,30057,27571,25290,23198,21279,19519,17904,16423,15064,13818,12675,11627,10665,9783,8973,8231,7550,6925,6353,5827,5345,4903,4497,4125,3784,3471,3184,2920,2679,2457,2254,2068,1896,1740,1596,1464,1343,1232,1130};   /* 32768 * 10^(-0.75 dB * step / 20) */
static volatile unsigned fading;
#if S3K_MUSIC_FADE_IN
/* TONGARA-EXTRAS: the game's fade in after the 1-up (zFadeInToPrevious, zDoMusicFadeIn): the
 * song comes back 48 dB down (64 steps of 0.75 dB) and rises a step every 2 driver frames, 128
 * frames in all. The Mega Drive keeps its drums and PSG silent until the end; in a recording
 * they can't be told apart, so they fade in with the rest. */
#define FADE_IN_STEPS 64u
static const uint16_t fade_in_gain[FADE_IN_STEPS]={130,142,155,169,184,201,219,239,260,284,309,337,368,401,437,476,519,566,617,673,734,800,872,950,1036,1130,1232,1343,1464,1596,1740,1896,2068,2254,2457,2679,2920,3184,3471,3784,4125,4497,4903,5345,5827,6353,6925,7550,8231,8973,9783,10665,11627,12675,13818,15064,16423,17904,19519,21279,23198,25290,27571,30057};   /* 32768 * 10^(-0.75 dB * (64 - step) / 20) */
static volatile unsigned fading_in;
static unsigned fade_in_played;   /* frames handed over since the fade in began */
static unsigned fade_in_next;     /* the songs opened fade in: set before the open, as the stream's start already plays */
#endif
static unsigned fade_played;   /* frames handed over since the fade began */
/* TONGARA-EXTRAS: the AICA already holds up to a quarter of a second of the song when a fade begins, so a fade
 * counted from the next samples was heard that much late, and a song started part way into it (Knuckles' theme,
 * 90 frames in) came in over louder music than the console's. The fade is counted from what is heard. (0: as before) */
#ifndef DC_FADE_AS_HEARD
#define DC_FADE_AS_HEARD 1
#endif
static uint64_t stream_began;  /* TONGARA-EXTRAS: when the stream started */
static unsigned fade_ahead;    /* TONGARA-EXTRAS: frames handed over and not yet heard as the fade began */
static volatile unsigned switch_wanted,reopen_wanted;
#ifndef DC_MUSIC_PRIO
#define DC_MUSIC_PRIO 1   /* TONGARA-EXTRAS: see music_need */
#endif
#if DC_MUSIC_PRIO
static volatile uint32_t fed_ms;   /* one word: read whole by the game's thread */
#endif
#ifndef DC_MUSIC_QUIT_AT_ONCE
#define DC_MUSIC_QUIT_AT_ONCE 1   /* TONGARA-EXTRAS: see reader_nap */
#endif
#ifndef DC_MUSIC_GIVE_WAY
#define DC_MUSIC_GIVE_WAY 1   /* TONGARA-EXTRAS: see reader_give_way */
#endif
#ifdef DC_LATE_LOG
unsigned s3k_lt_reader;static uint64_t lt_reader_up;   /* TEST ONLY: the reader's longest run without a nap or a turn given this frame */
static void lt_reader_mark(void) {unsigned r=(unsigned)(timer_us_gettime64()-lt_reader_up);if(lt_reader_up&&r>s3k_lt_reader)s3k_lt_reader=r;}
#endif
#if DC_MUSIC_GIVE_WAY
/* TONGARA-EXTRAS: the reader gives the game's thread its turn after each block it decodes. KallistiOS hands the
   processor over at a vblank only at its next tick (every 10 ms) or when the running thread waits: while a song
   was filling its first half second (a song started in play, a 1-up, after a pause) the reader decoded without a
   break, so the game's thread, woken at the vblank, waited up to 10 ms behind it. 3.7 ms of that, a dropped frame,
   was seen after an unpause. The song is decoded the same, in the same order. */
static void reader_give_way(void) {
#ifdef DC_LATE_LOG
    lt_reader_mark();   /* TEST ONLY */
#endif
    thd_pass();
#ifdef DC_LATE_LOG
    lt_reader_up=timer_us_gettime64();   /* TEST ONLY */
#endif
}
#define READER_GIVE_WAY() reader_give_way()
#else
#define READER_GIVE_WAY() ((void)0)
#endif
#if DC_MUSIC_QUIT_AT_ONCE
/* TONGARA-EXTRAS: the reader's naps end at a stop. A nap only ends at the scheduler's next tick (10 ms), and the
   game's thread waits for the reader to quit when a song ends or is stopped: 6 to 19 ms of its frame when the SEGA
   voice ended on the title screen, a dropped frame there. A stop now wakes the reader, which quits at once; the naps
   are as long as before otherwise. */
static int reader_wake;   /* (its address is what the reader naps on) */
static void reader_nap(unsigned ms) {
#ifdef DC_LATE_LOG
    lt_reader_mark();   /* TEST ONLY */
#endif
    int old=irq_disable();   /* (a stop between the look and the nap would not wake it) */
    if(!quitting) genwait_wait(&reader_wake,"music nap",ms);
    irq_restore(old);
#ifdef DC_LATE_LOG
    lt_reader_up=timer_us_gettime64();   /* TEST ONLY */
#endif
}
#define READER_NAP(ms) reader_nap(ms)
#else
#define READER_NAP(ms) thd_sleep(ms)
#endif
/* The worker feeds the AICA stream; between disc reads during a switch too. */
static void feed(void) {
    if(running) {mutex_lock(&stream_lock);if(running)snd_stream_poll(hnd);mutex_unlock(&stream_lock);}
#if DC_MUSIC_PRIO
    fed_ms=(uint32_t)timer_ms_gettime64();   /* TONGARA-EXTRAS: the sound chip's buffer last topped up (see music_need) */
#endif
}
void s3k_music_stream_feed(void) {feed();}   /* TONGARA-EXTRAS: in a long load (load_watch, s3k_dreamcast.c) */
#ifdef DC_PC_SAMPLER
unsigned s3k_mcost[6];   /* TEST ONLY: reads, their total and longest us; blocks decoded, their total and longest us */
#endif
static int read_at(file_t f,uint32_t at,void *to,unsigned bytes) {
    if(fs_seek(f,at,SEEK_SET)<0) return 0;
#ifdef DC_PC_SAMPLER
    uint64_t r0=timer_us_gettime64();ssize_t got=fs_read(f,to,bytes);unsigned rt=(unsigned)(timer_us_gettime64()-r0);
    s3k_mcost[0]++;s3k_mcost[1]+=rt;if(rt>s3k_mcost[2])s3k_mcost[2]=rt;
#else
    ssize_t got=fs_read(f,to,bytes);
#endif
    return got>=0&&(unsigned)got==bytes;
}
#if S3K_DCLOAD
/* TONGARA-EXTRAS: the dcload build: the songs come from the PC (dcload_net.h). With the cable out a read fails after a few
   seconds: the reader asks again until the PC is back or the song is stopped, and the song goes on where it was. While it
   waits it keeps the sound chip fed, which nothing else does: what is in hand is heard, then silence. */
#define DCLOAD_READER __attribute__((noinline,section(".text.dcload")))
DCLOAD_READER int s3k_music_stream_pc_wait(void) {   /* 1: the song is stopped, no more waiting for it */
    if(!worker||thd_get_current()!=worker) return 0;
    feed();return quitting!=0;
}
static DCLOAD_READER int read_until_there(file_t f,uint32_t at,void *to,unsigned bytes) {
    for(;;) {
        if(read_at(f,at,to,bytes)) return 1;
        if(quitting||thd_get_current()!=worker) return 0;
        feed();READER_NAP(20);
    }
}
#else
#define read_until_there read_at
#endif
static int step_ok(const uint8_t *seed) {
    for(unsigned ch=0;ch<2;ch++) {unsigned step=seed[ch*4u+2u]|((unsigned)seed[ch*4u+3u]<<8);if(step<127u||step>24576u) return 0;}
    return 1;
}
/* A stretch's header and loop join, from the header read at its place. 0: not valid. */
static int load_segment(file_t f,const uint8_t *h,uint32_t at,uint64_t size,Segment *g) {
    S3kMusicInfo *m=&g->info;
    if(!s3k_music_header(h,2048,size,m)) return 0;
    g->at=at;g->seam_width=0;
    if(m->codec!=4) return 1;
    g->seeds=at+s3k_music_rd32(h+44);
    if(!m->loop) return 1;
    int ends[2][2];unsigned positions[2]={m->loop_start,m->loop_end-1u};
    for(unsigned i=0;i<2;i++) {
        unsigned block=positions[i]/S3K_MUSIC_BLOCK;uint8_t seed[8];
        unsigned bytes=1024u*m->channels;
        if(!read_at(f,at+2048u+block*bytes,scratch,bytes)||!read_at(f,g->seeds+block*8u,seed,8)||!step_ok(seed)) return 0;
        feed();
        if(m->channels==1) s3k_music_decode_mono(scratch,seed,scratch_decoded);
        else s3k_music_decode_block(scratch,seed,scratch_decoded);
        for(unsigned ch=0;ch<2;ch++) ends[i][ch]=scratch_decoded[(positions[i]%S3K_MUSIC_BLOCK)*2u+ch];
    }
    g->seam_width=(m->loop_end-m->loop_start)/2u;if(g->seam_width>64u)g->seam_width=64u;
    for(unsigned ch=0;ch<2;ch++) {
        int join=(ends[0][ch]+ends[1][ch])/2;
        g->first_bias[ch]=join-ends[0][ch];g->last_bias[ch]=join-ends[1][ch];
    }
    return 1;
}
/* A song's headers and each part's loop joins, from an open file. A rate other
 * than 0 must match. 0: not a song. */
static int load_song(file_t f,unsigned rate,Song *s) {
    uint8_t first[2048] __attribute__((aligned(32))),hdr[2048] __attribute__((aligned(32)));
    ssize_t bytes=fs_total(f);
    if(bytes<2048||!read_at(f,0,first,sizeof first)) return 0;
    feed();
    s->parts=s3k_music_parts(first);
    if(s->parts>PARTS) return 0;
    for(unsigned k=0;k<s->parts;k++) {
        PartInfo *p=&s->part[k];S3kMusicRepeat r;
        uint64_t size=s3k_music_part_size(first,k,(uint64_t)bytes);
        uint32_t at=s3k_music_part_at(first,k);
        if(!size||(k&&!read_at(f,at,hdr,sizeof hdr))) return 0;
        feed();
        const uint8_t *h=k?hdr:first;
#if S3K_MUSIC_CLOCK
        s3k_music_clock(h,2048,&p->clock);   /* TONGARA-EXTRAS */
#endif
        if(!s3k_music_repeat(h,size,&r)||!load_segment(f,h,at,r.passes?r.tail:size,&p->seg[0])) return 0;
        p->passes=r.passes;p->info=p->seg[0].info;
        for(unsigned j=0;j<r.passes;j++) p->gain[j]=s3k_music_rd32(h+256u+4u*j);
        for(unsigned ch=0;ch<2;ch++) p->level[ch]=p->info.channels==1?s3k_music_rd32(h+80u+4u*ch):65536u;
        if(r.passes) {
            uint32_t level[2]={p->level[0],p->level[1]};
            if(!read_at(f,at+r.tail,hdr,sizeof hdr)) return 0;
            feed();
            const S3kMusicInfo *b=&p->seg[1].info;
            if(s3k_music_rd32(hdr+72)||!load_segment(f,hdr,at+r.tail,size-r.tail,&p->seg[1])||b->codec!=p->seg[0].info.codec||b->rate!=p->seg[0].info.rate||
               b->channels!=p->seg[0].info.channels||(b->channels==1&&(s3k_music_rd32(hdr+80)!=level[0]||s3k_music_rd32(hdr+84)!=level[1]))||
               !s3k_music_unrolled(&p->seg[0].info,b,r.passes,&p->info)) return 0;
        }
        const S3kMusicInfo *m=&p->info;
        if(rate&&m->rate!=rate) return 0;
        if(k&&(m->rate!=s->part[0].info.rate||!m->loop)) return 0;
        rate=m->rate;
    }
    return 1;
}
/* Where a part's sample is read: its stretch and the sample there, the gain it plays at, and how
   many samples follow on there before the next read must look again. */
static unsigned locate(const PartInfo *s,unsigned source,unsigned *segment,unsigned *offset,unsigned *gain) {
    const S3kMusicInfo *a=&s->seg[0].info;
    *segment=0;*offset=source;*gain=65536u;
    if(!s->passes) return s->info.loop_end-source;
    unsigned length=a->loop_end-a->loop_start,on=a->loop_start+s->passes*length;
    if(source<a->loop_start) return a->loop_end-source;
    if(source<on) {
        unsigned pass=(source-a->loop_start)/length,into=(source-a->loop_start)%length;
        *offset=a->loop_start+into;*gain=s->gain[pass];
        return length-into;
    }
    *segment=1;*offset=source-on;
    return s->info.loop_end-source;
}
static void forget_reads(void) {
    for(unsigned k=0;k<PARTS;k++) part[k].cache_segment=part[k].cache_first=part[k].decoded_block=part[k].seed_first=~0u;
}
/* The worker's side of a tempo switch. The ring's unplayed part is dropped and
 * the other file follows on from the sample the stream has reached, each part
 * mapped across to the same part. */
static void switch_song(void) {
    char path[160];
    mutex_lock(&stream_lock);snprintf(path,sizeof path,"%s",switch_path);switch_wanted=0;mutex_unlock(&stream_lock);
    file_t f=fs_open(path,O_RDONLY);feed();
    if(f==FILEHND_INVALID) return;            /* the song plays on at its tempo */
    static Song next;
    if(!load_song(f,song.part[0].info.rate,&next)) {
        fs_close(f);
        reopen_wanted=1;return;               /* another rate (or not a song): the game's thread reopens it */
    }
    mutex_lock(&stream_lock);
    if(!cut_pending) {                        /* a cut still to come stays where it is */
        unsigned lead=write_pos-read_pos;if(lead>SWITCH_LEAD)lead=SWITCH_LEAD;
        before=song;cut_pos=read_pos+(lead&~3u);cut_pending=1;
        for(unsigned k=0;k<song.parts;k++) cut_from[k]=s3k_music_position(&song.part[k].info,(uint64_t)played[k]+lead/4u);
    }
    uint64_t now=timer_us_gettime64();uint32_t heard[PARTS];
    for(unsigned k=0;k<song.parts;k++) {const S3kMusicInfo *m=&song.part[k].info;heard[k]=s3k_music_position(m,(uint64_t)initial[k]+(now-began)*m->rate/1000000u);}
    for(unsigned k=0;k<next.parts;k++) {
        unsigned from=k<song.parts?k:0u,was=k<before.parts?k:0u;
        const S3kMusicInfo *to=&next.part[k].info;
        initial[k]=MAP_PLACE(&song.part[from],&next.part[k],heard[from]);
        cut_sample[k]=s3k_music_position(to,MAP_PLACE(&before.part[was],&next.part[k],cut_from[was]));
        part[k].source=cut_sample[k];
    }
    began=now;write_pos=cut_pos;
    file_t old=fd;fd=f;song=next;forget_reads();
    snprintf(current_path,sizeof current_path,"%s",path);
    mutex_unlock(&stream_lock);
    fs_close(old);
    dbgio_printf("S3K-C music: switched to %s at %u\n",path,cut_sample[0]);
}
static void join_loop_block(Part *p,const Segment *s,unsigned block) {
    const S3kMusicInfo *m=&s->info;unsigned width=s->seam_width;
    if(!width)return;
    unsigned begin=block*S3K_MUSIC_BLOCK,end=begin+S3K_MUSIC_BLOCK;
    if((end<=m->loop_start||begin>=m->loop_start+width)&&
       (end<=m->loop_end-width||begin>=m->loop_end))return;
    for(unsigned i=0;i<S3K_MUSIC_BLOCK;i++) {
        unsigned sample=begin+i;
        for(unsigned ch=0;ch<2;ch++) {
            int v=p->decoded[2*i+ch];
            if(sample>=m->loop_start&&sample<m->loop_start+width)
                v+=s->first_bias[ch]*(int)(width-(sample-m->loop_start))/(int)width;
            if(sample>=m->loop_end-width&&sample<m->loop_end)
                v+=s->last_bias[ch]*(int)(width-(m->loop_end-1u-sample))/(int)width;
            p->decoded[2*i+ch]=(int16_t)(v>32767?32767:v< -32768?-32768:v);
        }
    }
}
/* A part's block of samples, from one of its stretches, into its decoded
 * buffer, read from the disc as needed. 0: the disc read failed or a
 * checkpoint is not valid. */
static int part_block(Part *p,const PartInfo *whole,unsigned segment,unsigned block) {
    const Segment *s=&whole->seg[segment];
    if(p->cache_segment!=segment) {p->cache_segment=segment;p->cache_first=p->decoded_block=p->seed_first=~0u;}
    if(p->decoded_block==block) return 1;
    const S3kMusicInfo *m=&s->info;
    unsigned adpcm=m->codec==4,per=(adpcm?S3K_MUSIC_BLOCK/2u:S3K_MUSIC_BLOCK*2u)*m->channels,fit=CACHE_BYTES/per;
    unsigned blocks=(m->total+S3K_MUSIC_BLOCK-1u)/S3K_MUSIC_BLOCK;
    if(p->cache_first==~0u||block<p->cache_first||block>=p->cache_first+p->cache_blocks) {
        p->cache_first=block-block%fit;
        p->cache_blocks=blocks-p->cache_first;if(p->cache_blocks>fit)p->cache_blocks=fit;
        unsigned bytes=p->cache_blocks*per;
        if(!adpcm&&bytes>(m->total-p->cache_first*S3K_MUSIC_BLOCK)*2u*m->channels) bytes=(m->total-p->cache_first*S3K_MUSIC_BLOCK)*2u*m->channels;
        if(!read_until_there(fd,s->at+2048u+p->cache_first*per,p->cache,bytes)) return 0;
    }
    const uint8_t *from=p->cache+(block-p->cache_first)*per;
    if(!adpcm) {
        if(m->channels==2) memcpy(p->decoded,from,per);
        else for(unsigned i=0;i<S3K_MUSIC_BLOCK;i++) {int16_t x;memcpy(&x,from+2u*i,2);p->decoded[2u*i]=p->decoded[2u*i+1u]=x;}
        p->decoded_block=block;return 1;
    }
    unsigned page=block&~255u;
    if(p->seed_first!=page) {
        unsigned need=(blocks-page)*8u;if(need>sizeof p->seed_page) need=sizeof p->seed_page;
        if(!read_until_there(fd,s->seeds+page*8u,p->seed_page,need)) return 0;
        for(unsigned i=0;i<need;i+=8u) if(!step_ok(p->seed_page+i)) return 0;
        p->seed_first=page;
    }
    uint64_t decode_begin=timer_us_gettime64();
    if(m->channels==1) s3k_music_decode_mono(from,p->seed_page+(block-page)*8u,p->decoded);
    else s3k_music_decode_block(from,p->seed_page+(block-page)*8u,p->decoded);
    join_loop_block(p,s,block);
    decode_us+=timer_us_gettime64()-decode_begin;decoded_blocks++;
#ifdef DC_PC_SAMPLER
    {unsigned dt=(unsigned)(timer_us_gettime64()-decode_begin);s3k_mcost[3]++;s3k_mcost[4]+=dt;if(dt>s3k_mcost[5])s3k_mcost[5]=dt;}
#endif
    p->decoded_block=block;return 1;
}
#ifndef DC_MUSIC_WAITS
#ifdef _arch_dreamcast
#define DC_MUSIC_WAITS DC_SFX_WORKER   /* TONGARA-EXTRAS: decoding ahead waits for the effects (see read_ahead; 0: takes turns with them) */
#else
#define DC_MUSIC_WAITS 0
#endif
#endif
#if DC_MUSIC_WAITS
extern unsigned dcrsdk_fm_mix_jobs(void);
#endif
static void *read_ahead(void *unused) {
    (void)unused;
    unsigned switched=0;
    forget_reads();
#ifdef DC_LATE_LOG
    lt_reader_up=timer_us_gettime64();   /* TEST ONLY */
#endif
    while(!quitting) {
        if(switch_wanted&&running) {switch_song();switched=1;}
        if(!switched) feed();                 /* after a switch, fill from the new file first */
        switched=0;
        /* A block's worth between feeds, in runs as long as every part has ready in its
           block and the ring has in one piece. */
        unsigned made=0,playing=1,reread=0;
#if DC_MUSIC_WAITS
        /* TONGARA-EXTRAS: with a second or more decoded in hand, no more while the effects' thread has a frame waiting: the
           sound chip is still topped up (feed, above), and the decoding is done in the next quiet moment */
        if(write_pos-read_pos>=128u*1024u&&dcrsdk_fm_mix_jobs()) {READER_NAP(2);continue;}
#endif
        while(made<S3K_MUSIC_BLOCK&&!io_error) {
            if(RING_BYTES-(write_pos-read_pos)<S3K_MUSIC_BLOCK*4u) break;
            unsigned at=write_pos&(RING_BYTES-1u),n=(RING_BYTES-at)/4u;
            if(n>S3K_MUSIC_BLOCK) n=S3K_MUSIC_BLOCK;
            playing=0;
            for(unsigned k=0;k<song.parts;k++) {
                Part *p=&part[k];const S3kMusicInfo *m=&song.part[k].info;
                if(p->source>=m->loop_end) {if(!m->loop) continue;p->source=m->loop_start;}
                unsigned run=locate(&song.part[k],p->source,&p->segment,&p->offset,&p->gain);
                for(unsigned ch=0;ch<2;ch++) p->factor[ch]=(unsigned)(((uint64_t)p->gain*song.part[k].level[ch]+32768u)>>16);
                if(!part_block(p,&song.part[k],p->segment,p->offset/S3K_MUSIC_BLOCK)) {
                    /* TONGARA-EXTRAS: a read that fails while the song plays is asked for again, not the song's end */
                    if(running) {p->cache_first=p->decoded_block=p->seed_first=~0u;reread=1;} else io_error=1;
                    break;
                }
                READER_GIVE_WAY();   /* TONGARA-EXTRAS */
                unsigned left=S3K_MUSIC_BLOCK-p->offset%S3K_MUSIC_BLOCK;
                if(left>run) left=run;
                if(n>left) n=left;
                playing|=1u<<k;
            }
            if(io_error||reread||!playing) break;
            int16_t *to=(int16_t *)(ring+at);
            if(playing==1u&&part[0].factor[0]==65536u&&part[0].factor[1]==65536u) memcpy(to,part[0].decoded+(part[0].offset%S3K_MUSIC_BLOCK)*2u,n*4u);
            else for(unsigned i=0;i<n*2u;i++) {
                int v=0;
                for(unsigned k=0;k<song.parts;k++) if(playing&(1u<<k)) {
                    int x=part[k].decoded[(part[k].offset%S3K_MUSIC_BLOCK)*2u+i];unsigned factor=part[k].factor[i&1u];
                    v+=factor==65536u?x:(int)((int64_t)x*factor/65536);
                }
                to[i]=(int16_t)(v>32767?32767:v< -32768?-32768:v);
            }
            READER_GIVE_WAY();   /* TONGARA-EXTRAS */
            __asm__ volatile("":::"memory");write_pos+=n*4u;made+=n;
            for(unsigned k=0;k<song.parts;k++) if(playing&(1u<<k)) part[k].source+=n;
        }
        if(io_error) break;
        if(reread) {feed();READER_NAP(20);continue;}   /* TONGARA-EXTRAS */
        if(!made) READER_NAP(2);              /* the ring is full, or the song has ended */   /* TONGARA-EXTRAS: was thd_sleep */
#if DC_MUSIC_PRIO
        /* TONGARA-EXTRAS: ahead of the game's thread, the rest of the ring is filled a block a millisecond once half a
           second is in hand, not in one go (four seconds of decoding at once would hold the game up) */
        else if(write_pos-read_pos>=64u*1024u) READER_NAP(1);
#endif
    }
    return NULL;
}
/* The stream's place and end, for code already holding the stream lock (the
 * callback runs under it); the game's thread uses the locking ones below. */
static uint32_t position_held(unsigned k) {
    const S3kMusicInfo *m=&song.part[k].info;
    if(hnd==SND_STREAM_INVALID) return initial[k];
    uint64_t elapsed=paused?0:timer_us_gettime64()-began;
    return s3k_music_position(m,(uint64_t)initial[k]+elapsed*m->rate/1000000u);
}
static void place_held(S3kMusicPlace *place) {
    memset(place,0,sizeof *place);
    for(unsigned k=0;k<song.parts;k++) place->sample[k]=position_held(k);
}
static int finished_held(void) {return !song.part[0].info.loop&&position_held(0)>=song.part[0].info.total;}
static void *callback(snd_stream_hnd_t stream,int req,int *got) {
    (void)stream;
    unsigned n=req>0?(unsigned)req:0u;if(n>sizeof output) n=sizeof output;n&=~3u;
    unsigned available=write_pos-read_pos,take=available<n?available:n;
    unsigned at=read_pos&(RING_BYTES-1u),first=RING_BYTES-at;if(first>take) first=take;
    memcpy(output,ring+at,first);memcpy(output+first,ring,take-first);
    if(fading) {
        int16_t *frame=(int16_t *)output;unsigned step_frames=song.part[0].info.rate/10u;
        for(unsigned i=0;i<take/4u;i++,frame+=2,fade_played++) {
            unsigned step=fade_played/step_frames;
            unsigned gain=step<FADE_STEPS?fade_gain[step]:0u;
            frame[0]=(int16_t)(frame[0]*(int)gain/32768);frame[1]=(int16_t)(frame[1]*(int)gain/32768);
        }
    }
#if S3K_MUSIC_FADE_IN
    if(fading_in) {   /* TONGARA-EXTRAS */
        int16_t *frame=(int16_t *)output;unsigned step_frames=song.part[0].info.rate/30u;
        for(unsigned i=0;i<take/4u&&fading_in;i++,frame+=2,fade_in_played++) {
            unsigned step=fade_in_played/step_frames;
            if(step>=FADE_IN_STEPS) {fading_in=0;break;}
            unsigned gain=fade_in_gain[step];
            frame[0]=(int16_t)(frame[0]*(int)gain/32768);frame[1]=(int16_t)(frame[1]*(int)gain/32768);
        }
    }
#endif
    __asm__ volatile("":::"memory");read_pos+=take;
    if(cut_pending&&(int)(read_pos-cut_pos)>=0) {
        cut_pending=0;
        for(unsigned k=0;k<song.parts;k++) played[k]=s3k_music_position(&song.part[k].info,(uint64_t)cut_sample[k]+(read_pos-cut_pos)/4u);
    }
    else {
        const Song *s=cut_pending?&before:&song;
        for(unsigned k=0;k<s->parts;k++) played[k]=s3k_music_position(&s->part[k].info,(uint64_t)played[k]+take/4u);
    }
    if(take<n) {memset(output+take,0,n-take);if(song.part[0].info.loop||!finished_held()) {underruns++;total_underruns++;}}
    *got=(int)n;return output;
}
#if DC_STREAM_DIRECT
static size_t callback_direct(snd_stream_hnd_t stream,uintptr_t left,uintptr_t right,size_t bytes) {   /* TONGARA-EXTRAS: see stream_direct.h */
    int got=0;const int16_t *pcm=(const int16_t *)callback(stream,(int)bytes,&got);return s3k_stream_direct_put(left,right,pcm,got,STREAM_BYTES/2u);
}
#endif
#ifndef DC_MUSIC_OPEN_ASYNC
#define DC_MUSIC_OPEN_ASYNC 1   /* TONGARA-EXTRAS: a song opened on a thread of its own (0: on the game's, as before) */
#endif
#ifndef DC_MUSIC_PRIO
/* TONGARA-EXTRAS: the song's opener and its reader run behind the game's thread, in the time it waits for the
   vblank, and ahead of it only while the song is behind. At the game's own priority they took turns with it in a
   busy frame (a frame late as a song began), and with the palette's wait gone (DC_PALETTE_LATE) a song opened in a
   busy stretch (a boss, an act's start) went 3 seconds undecoded and was given up: no music. Always ahead, a new
   song's first half second was decoded in one go while the game stood still (82 ms at the special stage's start).
   A block of song (64 ms of it) takes about 1 ms to decode, so the waits are plenty. They go ahead when its start is
   a quarter second late, under a quarter second of it is decoded, or the sound chip's buffer (128 ms) has gone 40 ms
   unfed, and back behind once 0.75 s is decoded and the chip fed (see music_need). 0: the game's priority always,
   as before. */
#define DC_MUSIC_PRIO 1
#endif
#if DC_MUSIC_PRIO
static volatile int music_up;   /* the song is behind: its threads go ahead of the game's */
static kthread_t *set_thread;static int set_up;   /* the thread music_need last set, and how: none once a new song is asked for (a new thread can have an old one's address) */
#endif
#if DC_MUSIC_PRIO||defined(DC_MUSIC_LOG)
static uint64_t opened_at;      /* when the game asked for the song being opened */
#define MUSIC_PRIO(up) ((up)?PRIO_DEFAULT-1:PRIO_DEFAULT+1)
#endif
#if DC_MUSIC_OPEN_ASYNC
/* TONGARA-EXTRAS: the song being opened (see open_later): asked about meanwhile, it is at its start place, playing. */
static volatile int opening;
static struct {char path[160];S3kMusicPlace place;int has_place;uint32_t sample;Song old;int has_old;} asked;
static uint32_t asked_sample(unsigned k) {return asked.has_place?asked.place.sample[k]:asked.sample;}
static void wait_open(void);
/* TONGARA-EXTRAS: the open failed: the song is still owed, counted as opening, and asked for again (open_again) */
static volatile int lost;static int lost_paused;static uint32_t lost_ms;
static volatile int stopping;   /* TONGARA-EXTRAS: a song being stopped (stop_later): 1, and 2 once it is */
#else
static const int opening=0,lost=0,stopping=0;
static uint32_t asked_sample(unsigned k) {(void)k;return 0;}
static void wait_open(void);
#endif
uint32_t s3k_music_stream_position(void) {
    if(opening) return asked_sample(0);   /* TONGARA-EXTRAS */
    mutex_lock(&stream_lock);uint32_t position=position_held(0);mutex_unlock(&stream_lock);return position;
}
void s3k_music_stream_place(S3kMusicPlace *place) {if(opening) {for(unsigned k=0;k<PARTS;k++) place->sample[k]=asked_sample(k);return;}   /* TONGARA-EXTRAS */
    mutex_lock(&stream_lock);place_held(place);mutex_unlock(&stream_lock);}
unsigned s3k_music_stream_underruns(void) {return total_underruns;}
int s3k_music_stream_playing(void) {return opening||(!stopping&&hnd!=SND_STREAM_INVALID);}   /* TONGARA-EXTRAS: opening: playing */
int s3k_music_stream_finished(void) {if(opening) return 0;   /* TONGARA-EXTRAS */
    mutex_lock(&stream_lock);int finished=finished_held();mutex_unlock(&stream_lock);return finished;}
#if S3K_MUSIC_ONE_UP_LEAD
int s3k_music_stream_ends_within(unsigned frames) {   /* TONGARA-EXTRAS */
    if(opening) return 0;
    mutex_lock(&stream_lock);
    const S3kMusicInfo *m=&song.part[0].info;
    int within=!m->loop&&(uint64_t)position_held(0)+(uint64_t)frames*m->rate/60u>=m->total;
    mutex_unlock(&stream_lock);return within;
}
#endif
/* TONGARA-EXTRAS: its file's last S3K_MUSIC_ONE_SHOT_TAIL frames are the quiet after its tracks stop. */
int s3k_music_stream_notes_over(void) {
    if(opening) return 0;   /* TONGARA-EXTRAS */
    mutex_lock(&stream_lock);
    const S3kMusicInfo *m=&song.part[0].info;
    uint32_t tail=(uint32_t)((uint64_t)S3K_MUSIC_ONE_SHOT_TAIL*m->rate/60u);
    int over=!m->loop&&(uint64_t)position_held(0)+tail>=m->total;
    mutex_unlock(&stream_lock);return over;
}
#ifdef DC_LATE_LOG
extern kthread_t *s3k_lt_main;unsigned s3k_lt_max[4];volatile int s3k_lt_maxnew;   /* TEST ONLY: the game thread's longest stop (reader join, stream) and open (wait, file check) */
#endif
static void stop_stream(void) {
#ifdef DC_LATE_LOG
    extern unsigned s3k_lt_open[2];uint64_t t0=timer_us_gettime64();   /* TEST ONLY */
#endif
    mutex_lock(&stream_lock);running=0;mutex_unlock(&stream_lock);   /* TONGARA-EXTRAS: no feed from load_watch left in it */
#if DC_MUSIC_QUIT_AT_ONCE
    running=0;quitting=1;genwait_wake_all(&reader_wake);if(worker) {thd_join(worker,NULL);worker=NULL;}   /* TONGARA-EXTRAS: the reader's nap ends */
#else
    running=0;quitting=1;if(worker) {thd_join(worker,NULL);worker=NULL;}
#endif
#ifdef DC_LATE_LOG
    uint64_t t1=timer_us_gettime64();   /* TEST ONLY */
#endif
    if(hnd!=SND_STREAM_INVALID) {snd_stream_stop(hnd);snd_stream_destroy(hnd);hnd=SND_STREAM_INVALID;}
#ifdef DC_LATE_LOG
    if(thd_get_current()==s3k_lt_main){unsigned a=(unsigned)(t1-t0),c=(unsigned)(timer_us_gettime64()-t1);s3k_lt_open[0]+=a;s3k_lt_open[1]+=c;
     if(a>s3k_lt_max[0])s3k_lt_max[0]=a;if(c>s3k_lt_max[1])s3k_lt_max[1]=c;s3k_lt_maxnew=1;}   /* TEST ONLY */
#endif
    if(fd!=FILEHND_INVALID) {fs_close(fd);fd=FILEHND_INVALID;}
    if(underruns||io_error) dbgio_printf("S3K-C music: underruns=%u read-error=%u\n",underruns,io_error);
    if(decoded_blocks) dbgio_printf("S3K-C music ADPCM: %u decoded blocks, %lu us total decode work\n",decoded_blocks,(unsigned long)decode_us);
    decoded_blocks=0;decode_us=0;underruns=io_error=0;
    read_pos=write_pos=0;paused=0;switch_wanted=reopen_wanted=cut_pending=0;
}
/* A new song, or no song: any fade is over. A resume or another rate's file
 * keeps it (open_music on its own). */
static int stop_later(void);
#if S3K_MUSIC_FADE_IN
void s3k_music_stream_stop(void) {wait_open();if(stop_later()) return;stop_stream();fading=0;fading_in=0;}   /* TONGARA-EXTRAS: and the fade in */
void s3k_music_stream_fade_in(int on) {fade_in_next=on!=0;}   /* TONGARA-EXTRAS */
#else
void s3k_music_stream_stop(void) {wait_open();if(stop_later()) return;stop_stream();fading=0;}
#endif
void s3k_music_stream_fade(void) {
    if(stopping) return;    /* TONGARA-EXTRAS */
    if(lost) wait_open();   /* TONGARA-EXTRAS: a song still owed is let go */
    mutex_lock(&stream_lock);fade_ahead=0;
#if DC_FADE_AS_HEARD   /* TONGARA-EXTRAS */
    if(!opening&&hnd!=SND_STREAM_INVALID&&!paused) {
        const uint64_t heard=(timer_us_gettime64()-stream_began)*song.part[0].info.rate/1000000u;
        const int64_t ahead=(int64_t)(uint64_t)(read_pos/4u)-(int64_t)heard;
        fade_ahead=ahead<0?0u:ahead>(int64_t)(STREAM_BYTES/2u)?STREAM_BYTES/2u:(unsigned)ahead;
    }
#endif
    fade_played=fade_ahead;fading=1;mutex_unlock(&stream_lock);
}
int s3k_music_stream_faded(void) {
    if(opening) return 0;   /* TONGARA-EXTRAS */
    if(fading&&hnd==SND_STREAM_INVALID) return 1;   /* TONGARA-EXTRAS: nothing plays: nothing left to fade */
    mutex_lock(&stream_lock);int faded=fading&&fade_played>=FADE_STEPS*(song.part[0].info.rate/10u)+fade_ahead;mutex_unlock(&stream_lock);return faded;
}
/* A song from each part's place, or from one sample of the song for every part
 * (each wraps at its own loop). Places from another file are mapped across. */
static int open_music(const char *path,const S3kMusicPlace *place,uint32_t sample,const Song *old) {
    char next_path[160];snprintf(next_path,sizeof next_path,"%s",path);
    stop_stream();
    fd=fs_open(next_path,O_RDONLY);if(fd==FILEHND_INVALID) return 0;
    if(!load_song(fd,0,&song)) {stop_stream();return 0;}
    for(unsigned k=0;k<song.parts;k++) {
        const S3kMusicInfo *m=&song.part[k].info;unsigned from=old&&k>=old->parts?0u:k;
        uint32_t at=place?place->sample[from]:sample;
        if(old) at=MAP_PLACE(&old->part[from],&song.part[k],at);
        initial[k]=s3k_music_position(m,at);part[k].source=initial[k];played[k]=initial[k];
    }
    quitting=io_error=underruns=0;read_pos=write_pos=0;
    snprintf(current_path,sizeof current_path,"%s",next_path);
    worker=thd_create(false,read_ahead,NULL);if(!worker) {stop_stream();return 0;}
#ifdef DC_LATE_LOG
    if(worker) thd_set_label(worker,"mrdr");   /* TEST ONLY */
#endif
#if DC_MUSIC_PRIO
    thd_set_prio(worker,MUSIC_PRIO(music_up));   /* TONGARA-EXTRAS (DC_MUSIC_PRIO) */
#endif
    /* Prefill once at a track transition. Playback performs no synchronous reads. */
    uint64_t deadline=timer_us_gettime64()+3000000u;
    while(write_pos<CACHE_BYTES*2u&&!io_error&&timer_us_gettime64()<deadline) {
        if(!song.part[0].info.loop&&part[0].source>=song.part[0].info.total) break;
#if DC_MUSIC_PRIO
        if(music_up) thd_set_prio(worker,MUSIC_PRIO(1));   /* TONGARA-EXTRAS: the start is late (see music_need) */
#endif
        thd_sleep(2);
    }
    if(io_error||write_pos==0) {stop_stream();return 0;}
    hnd=snd_stream_alloc(callback,STREAM_BYTES);if(hnd==SND_STREAM_INVALID) {stop_stream();return 0;}
#if DC_STREAM_DIRECT
    snd_stream_set_callback_direct(hnd,callback_direct);   /* TONGARA-EXTRAS */
#endif
    began=stream_began=timer_us_gettime64();snd_stream_start(hnd,song.part[0].info.rate,1);snd_stream_volume(hnd,volume);
#if defined(DC_MUSIC_LOG)&&DC_MUSIC_OPEN_ASYNC
    {extern volatile unsigned mlog_started;mlog_started=1u+(unsigned)((began-opened_at)/1000u);}   /* TEST ONLY */
#endif
    __asm__ volatile("":::"memory");running=1;
    dbgio_printf("S3K-C music: %s %s %u Hz intro %u loop %u..%u (%s), %u part%s\n",next_path,song.part[0].info.codec==4?"block ADPCM":"PCM16",(unsigned)song.part[0].info.rate,
                 (unsigned)song.part[0].info.loop_start,(unsigned)song.part[0].info.loop_start,(unsigned)song.part[0].info.loop_end,song.part[0].info.loop?"loop":"one-shot",song.parts,song.parts>1u?"s":"");
    return 1;
}
#if DC_MUSIC_OPEN_ASYNC
/* TONGARA-EXTRAS: a song's open (the last song stopped, its header read off the disc, its first half second
 * decoded, the stream started) took the game's frame 25 to 95 ms at every new song: a stall in menus and between
 * scenes. Here the game only checks the file is there and hands the rest to a thread; every call after waits for
 * that open first, and the questions asked meanwhile are answered as for the song about to play. The song itself,
 * its fades, joins and loops, plays as before: only who waits for its start has changed. */
static kthread_t *opener;
#ifdef DC_MUSIC_LOG
/* TEST ONLY (not for release): each song's start (ms from the game's ask), its threads going ahead of the game and
   back, and missed music, kept by the game's thread and written to the memory card (/vmu/a1/MUSLOG) every 3 s. */
volatile unsigned mlog_started;
static char mlog[6144];static unsigned mlog_len;static volatile int mlog_dirty;
static void mlog_add(const char *line) {
    unsigned n=(unsigned)strlen(line);
    if(mlog_len+n>=sizeof mlog) return;   /* full: the rest left out */
    memcpy(mlog+mlog_len,line,n);mlog_len+=n;mlog[mlog_len]=0;mlog_dirty=1;
}
static void *mlog_writer(void *unused) {
    (void)unused;static char copy[6144];
    for(;;) {
        thd_sleep(10000);
        if(!mlog_dirty) continue;
        mlog_dirty=0;memcpy(copy,mlog,sizeof copy);
        {extern volatile unsigned s3k_lt_vmu;s3k_lt_vmu|=1u;}
        file_t f=fs_open("/vmu/a1/MUSLOG",O_WRONLY|O_TRUNC);if(f!=FILEHND_INVALID){fs_write(f,copy,sizeof copy);fs_close(f);}
        {extern volatile unsigned s3k_lt_vmu,s3k_lt_vmu_done;s3k_lt_vmu&=~1u;s3k_lt_vmu_done|=1u;}
    }
    return NULL;
}
#endif
static void *open_thread(void *unused) {
    (void)unused;
#if DC_MUSIC_PRIO
    /* TONGARA-EXTRAS: a failed open (a disc read that came back short) is tried once more before the song is lost */
    for(unsigned tries=0;tries<2u;tries++)
        if(open_music(asked.path,asked.has_place?&asked.place:NULL,asked.sample,asked.has_old?&asked.old:NULL)) {__asm__ volatile("":::"memory");opening=0;return NULL;}
#else
    if(open_music(asked.path,asked.has_place?&asked.place:NULL,asked.sample,asked.has_old?&asked.old:NULL)) {__asm__ volatile("":::"memory");opening=0;return NULL;}
#endif
    lost_ms=(uint32_t)timer_ms_gettime64();__asm__ volatile("":::"memory");lost=1;return NULL;
}
static void join_opener(void) {if(opener) {thd_join(opener,NULL);opener=NULL;}}
static void wait_open(void) {join_opener();if(lost) lost=lost_paused=opening=0;stopping=0;}
/* TONGARA-EXTRAS: stopping a song waits for its reader, which may be in the middle of a read off the disc: on the game's
   thread that held a frame up, seen as the big ring's white flash began. Another thread waits instead; the sound stops
   as soon as it did, and every call that needs it over waits for it (wait_open). */
static void *stop_thread(void *unused) {
    (void)unused;stop_stream();fading=0;
#if S3K_MUSIC_FADE_IN
    fading_in=0;
#endif
    __asm__ volatile("":::"memory");stopping=2;return NULL;
}
static int stop_later(void) {   /* 0: nothing plays, or no thread: stopped here */
    if(hnd==SND_STREAM_INVALID||!worker) return 0;
    stopping=1;opener=thd_create(false,stop_thread,NULL);
    if(!opener) {stopping=0;return 0;}
#if DC_MUSIC_PRIO
    thd_set_prio(opener,MUSIC_PRIO(1));thd_set_prio(worker,MUSIC_PRIO(1));   /* (what the reader has left to do comes first, as before) */
#endif
    return 1;
}
static int start_opener(void) {
#if DC_MUSIC_PRIO
    opened_at=timer_us_gettime64();music_up=0;set_thread=NULL;
#elif defined(DC_MUSIC_LOG)
    opened_at=timer_us_gettime64();
#endif
    opening=1;opener=thd_create(false,open_thread,NULL);
    if(!opener) return 0;
#ifdef DC_LATE_LOG
    thd_set_label(opener,"mopn");   /* TEST ONLY */
#endif
#if DC_MUSIC_PRIO
    thd_set_prio(opener,MUSIC_PRIO(0));   /* TONGARA-EXTRAS */
#endif
    return 1;
}
/* TONGARA-EXTRAS: once a frame: a song whose open failed is opened again, five times a second, until it plays or
   another is asked for. It was left silent, with nothing to start it, until the next song. */
static void open_again(void) {
    if(!lost||lost_paused||(uint32_t)timer_ms_gettime64()-lost_ms<200u) return;
    if(fading) {wait_open();return;}   /* faded out before it was ever heard */
    join_opener();lost=0;
    dbgio_printf("S3K-C music: %s did not open; asked for again\n",asked.path);
    if(!start_opener()) {lost_ms=(uint32_t)timer_ms_gettime64();lost=1;}
}
/* TONGARA-EXTRAS: the disc's songs, listed once. A look on the disc for each song asked for held the game up while the
   drive was busy with a read, and a look that failed left the song out. A number stands for each name; one not in the
   list is still looked for on the disc. */
#define SONG_FILES 512u
static uint32_t name_number(const char *name) {
    uint32_t n=2166136261u;
    for(;*name;name++) n=(n^(uint32_t)(*name>='A'&&*name<='Z'?*name+32:*name))*16777619u;
    return n;
}
static int opens(const char *path) {
    file_t f=FILEHND_INVALID;for(unsigned tries=0;tries<3u&&f==FILEHND_INVALID;tries++) f=fs_open(path,O_RDONLY);
    if(f==FILEHND_INVALID) return 0;
    fs_close(f);return 1;
}
int s3k_music_stream_there(const char *path) {
#if !S3K_DCLOAD
    static uint32_t *files;static unsigned count,listed;
    const char *name=strrchr(path,'/');
    if(!listed&&name) {
        char folder[160];snprintf(folder,sizeof folder,"%.*s",(int)(name-path),path);
        file_t d=fs_open(folder,O_RDONLY|O_DIR);
        if(d!=FILEHND_INVALID) {
            files=malloc(SONG_FILES*sizeof *files);
            for(dirent_t *e;files&&count<SONG_FILES&&(e=fs_readdir(d))!=NULL;) files[count++]=name_number(e->name);
            fs_close(d);
        }
        listed=1;
        dbgio_printf("S3K-C music: %u names in %s\n",count,folder);
    }
    if(name) for(unsigned i=0;i<count;i++) if(files[i]==name_number(name+1)) return 1;
#endif
    return opens(path);
}
static int open_later(const char *path,const S3kMusicPlace *place,uint32_t sample,const Song *old) {
#ifdef DC_LATE_LOG
    uint64_t t0=timer_us_gettime64();   /* TEST ONLY */
#endif
    wait_open();
#ifdef DC_LATE_LOG
    uint64_t t1=timer_us_gettime64();   /* TEST ONLY */
#endif
    if(!s3k_music_stream_there(path)) return 0;   /* (a missing file is still told at once) */
#ifdef DC_LATE_LOG
    {unsigned a=(unsigned)(t1-t0),c=(unsigned)(timer_us_gettime64()-t1);if(a>s3k_lt_max[2])s3k_lt_max[2]=a;if(c>s3k_lt_max[3])s3k_lt_max[3]=c;s3k_lt_maxnew=1;}   /* TEST ONLY */
#endif
    snprintf(asked.path,sizeof asked.path,"%s",path);asked.has_place=place!=NULL;if(place) asked.place=*place;
    asked.sample=sample;asked.has_old=old!=NULL;if(old) asked.old=*old;
    if(!start_opener()) {opening=0;return open_music(path,place,sample,old);}
    return 1;
}
#ifdef DC_PC_SAMPLER
kthread_t *s3k_music_threads(int which) {return which?opener:worker;}   /* TEST ONLY: for the sampler */
#endif
#define OPEN_MUSIC open_later
#else
#define OPEN_MUSIC open_music
static void wait_open(void) {}
static int stop_later(void) {return 0;}
#endif
#if S3K_MUSIC_FADE_IN   /* TONGARA-EXTRAS: a new song starts its fade in, or ends one going */
int s3k_music_stream_open_at(const char *path,uint32_t sample) {fading=0;fade_in_played=0;fading_in=fade_in_next;return OPEN_MUSIC(path,0,sample,NULL);}
int s3k_music_stream_open_place(const char *path,const S3kMusicPlace *place) {fading=0;fade_in_played=0;fading_in=fade_in_next;return OPEN_MUSIC(path,place,0,NULL);}
int s3k_music_stream_open(const char *path) {fading=0;fade_in_played=0;fading_in=fade_in_next;return OPEN_MUSIC(path,0,0,NULL);}
#else
int s3k_music_stream_open_at(const char *path,uint32_t sample) {fading=0;return OPEN_MUSIC(path,0,sample,NULL);}
int s3k_music_stream_open_place(const char *path,const S3kMusicPlace *place) {fading=0;return OPEN_MUSIC(path,place,0,NULL);}
int s3k_music_stream_open(const char *path) {fading=0;return OPEN_MUSIC(path,0,0,NULL);}
#endif
static int reopen(const char *path) {
    wait_open();static Song old;old=song;S3kMusicPlace place;s3k_music_stream_place(&place);return OPEN_MUSIC(path,&place,0,&old);
}
/* Playing: the worker switches without a break. Paused or stopped: reopened. */
int s3k_music_stream_switch(const char *path) {
#if DC_MUSIC_OPEN_ASYNC
    join_opener();
    if(lost) {snprintf(asked.path,sizeof asked.path,"%s",path);return 1;}   /* TONGARA-EXTRAS: still owed: this file, then */
#endif
    wait_open();
    if(hnd==SND_STREAM_INVALID||paused||!running) return reopen(path);
    mutex_lock(&stream_lock);snprintf(switch_path,sizeof switch_path,"%s",path);switch_wanted=1;mutex_unlock(&stream_lock);
    return 1;
}
void s3k_music_stream_pause(int pause) {
#if DC_MUSIC_OPEN_ASYNC
    join_opener();
    if(lost) {lost_paused=pause;return;}   /* TONGARA-EXTRAS: still owed after the pause */
#endif
    wait_open();
    if(hnd==SND_STREAM_INVALID||paused==(unsigned)!!pause) return;
    if(pause) {
        S3kMusicPlace place;s3k_music_stream_place(&place);
        for(unsigned k=0;k<PARTS;k++) initial[k]=place.sample[k];
        paused=1;running=0;mutex_lock(&stream_lock);snd_stream_stop(hnd);mutex_unlock(&stream_lock);
    }
    else if(switch_wanted) {char path[160];snprintf(path,sizeof path,"%s",switch_path);reopen(path);}   /* a switch asked for just before the pause */
    else {
        S3kMusicPlace place;memset(&place,0,sizeof place);
        for(unsigned k=0;k<PARTS;k++) place.sample[k]=initial[k];
        char path[160];snprintf(path,sizeof path,"%s",current_path);OPEN_MUSIC(path,&place,0,NULL);
    }
}
void s3k_music_stream_volume(unsigned v) {volume=v>255?255:v;if(!stopping&&hnd!=SND_STREAM_INVALID){mutex_lock(&stream_lock);snd_stream_volume(hnd,volume);mutex_unlock(&stream_lock);}}
/* Playback is serviced by the worker, independently of game frame rate. A
 * switch to a file at another rate needs the stream restarted, from here. */
#if DC_MUSIC_PRIO
/* TONGARA-EXTRAS: once a frame on the game's thread, which alone joins the opener and stops the reader (so neither
   is gone while it sets them): the song's threads ahead of the game's while it is behind (DC_MUSIC_PRIO). The opener
   takes the reader it makes ahead with it. */
static void music_need(void) {
    if(lost||stopping) return;   /* its thread is over, or not this one's to set */
    unsigned lead=write_pos-read_pos;int up=music_up;
#if DC_MUSIC_OPEN_ASYNC
    if(opening) up=timer_us_gettime64()-opened_at>250000u;
    else
#endif
    if(running) {int late=(uint32_t)timer_ms_gettime64()-fed_ms>40u;up=lead<32u*1024u||late?1:lead>=96u*1024u?0:up;}   /* the chip's buffer holds 128 ms */
    else up=0;
    music_up=up;
#if DC_MUSIC_OPEN_ASYNC
    kthread_t *t=opening?opener:worker;
#else
    kthread_t *t=worker;
#endif
#ifdef DC_MUSIC_LOG
    if(up!=set_up&&t){char line[64];unsigned ms=(unsigned)(timer_ms_gettime64()/100u);
     snprintf(line,sizeof line,"%u.%u %s LEAD %u FED %u MS AGO\n",ms/10u,ms%10u,up?"AHEAD":"BEHIND",lead,(unsigned)((uint32_t)timer_ms_gettime64()-fed_ms));mlog_add(line);}
#endif
    if(t&&(t!=set_thread||up!=set_up)) {thd_set_prio(t,MUSIC_PRIO(up));set_thread=t;set_up=up;}
}
#endif
void s3k_music_stream_poll(void) {
#if DC_MUSIC_OPEN_ASYNC
    if(stopping) {if(stopping==2) wait_open();return;}   /* TONGARA-EXTRAS */
    open_again();   /* TONGARA-EXTRAS */
    if(!opening&&running&&io_error) {char path[160];snprintf(path,sizeof path,"%s",current_path);reopen(path);}   /* (a read that failed just as the song started) */
#endif
    if(reopen_wanted) {char path[160];snprintf(path,sizeof path,"%s",switch_path);reopen_wanted=0;reopen(path);}
#ifdef DC_MUSIC_LOG
    {static int started;if(!started){started=1;kthread_t *w=thd_create(true,mlog_writer,NULL);if(w)thd_set_prio(w,PRIO_DEFAULT+5);}
     static unsigned seen_under;char line[96];unsigned ms=(unsigned)(timer_ms_gettime64()/100u);
     if(mlog_started){snprintf(line,sizeof line,"%u.%u START %s %u MS\n",ms/10u,ms%10u,current_path+(strlen(current_path)>12u?strlen(current_path)-12u:0u),mlog_started-1u);mlog_started=0;mlog_add(line);}
#ifdef DC_LATE_LOG
     if(s3k_lt_maxnew){s3k_lt_maxnew=0;snprintf(line,sizeof line,"%u.%u MAX JOIN %u STOP %u WAIT %u CHECK %u\n",ms/10u,ms%10u,s3k_lt_max[0],s3k_lt_max[1],s3k_lt_max[2],s3k_lt_max[3]);mlog_add(line);}   /* TEST ONLY */
#endif
     if(total_underruns!=seen_under){snprintf(line,sizeof line,"%u.%u UNDERRUNS %u\n",ms/10u,ms%10u,total_underruns);seen_under=total_underruns;mlog_add(line);}}
#endif
#if DC_MUSIC_PRIO
    music_need();   /* TONGARA-EXTRAS */
#endif
}
