/* Portable sample cursor/metadata contract. All positions are stereo PCM frames. */
#ifndef S3K_DC_MUSIC_FORMAT_H
#define S3K_DC_MUSIC_FORMAT_H
#include <stdint.h>
#include <stddef.h>
#include <string.h>
typedef struct {uint32_t rate,total,loop_start,loop_end,loop,codec,channels;} S3kMusicInfo;   /* TONGARA-EXTRAS: channels */
static inline uint32_t s3k_music_rd32(const uint8_t *p) {return p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
/* TONGARA-EXTRAS: a part of a song in parts (below) may be one channel (32: 1), played in each
   speaker at a level of its own (80 left, 84 right; 65536 full). Its blocks are half the size. */
static inline int s3k_music_header(const uint8_t *h,size_t bytes,uint64_t file_size,S3kMusicInfo *m) {
    if(bytes<40) return 0;
    m->channels=s3k_music_rd32(h+32);
    if(m->channels!=1&&m->channels!=2) return 0;
    m->codec=s3k_music_rd32(h+36);
    uint64_t blocks=((uint64_t)s3k_music_rd32(h+8)+2047u)/2048u,block_bytes=1024u*m->channels;
    if(m->codec==16) {if(memcmp(h,"S3P2",4))return 0;}
    else if(m->codec==4) {
        if(bytes<52||memcmp(h,"S3A4",4)||s3k_music_rd32(h+40)!=block_bytes)return 0;
        if(s3k_music_rd32(h+44)!=2048u+blocks*block_bytes||s3k_music_rd32(h+48)!=blocks*8u)return 0;
    }
    else return 0;
    if(m->channels==1&&(bytes<88||s3k_music_rd32(h+80)>65536u||s3k_music_rd32(h+84)>65536u)) return 0;
    m->rate=s3k_music_rd32(h+4);m->total=s3k_music_rd32(h+8);m->loop_start=s3k_music_rd32(h+12);
    m->loop_end=s3k_music_rd32(h+16);m->loop=s3k_music_rd32(h+20);
    uint64_t payload=m->codec==4?blocks*(block_bytes+8u):(uint64_t)m->total*2u*m->channels;
    return m->rate>=8000&&m->rate<=48000&&m->total&&m->total<=UINT32_MAX/4u&&m->loop<=1&&m->loop_end==m->total&&
           (!m->loop||m->loop_start<m->loop_end)&&file_size>=2048u+payload&&
           file_size-(2048u+payload)<4096u;
}
static inline uint32_t s3k_music_position(const S3kMusicInfo *m,uint64_t position) {
    if(position<m->loop_end) return (uint32_t)position;
    if(!m->loop) return m->total;
    return m->loop_start+(uint32_t)((position-m->loop_start)%(m->loop_end-m->loop_start));
}
/* A place in one tempo's file to the same place in the other's. Both are the
   song from its first sample at a steady speed, and both loops are the same
   stretch of it, so the loop lengths give the speed ratio. The loop starts
   can't line them up: a loop back to the song's start is written as starting
   one second in, in both files. A place past the other's loop end wraps. */
static inline uint32_t s3k_music_map(const S3kMusicInfo *old,const S3kMusicInfo *next,uint32_t p) {
    p=s3k_music_position(old,p);
    if(old->loop&&next->loop) return s3k_music_position(next,(uint64_t)p*(next->loop_end-next->loop_start)/(old->loop_end-old->loop_start));
    return s3k_music_position(next,(uint64_t)p*next->rate/old->rate);
}
/* TONGARA-EXTRAS: a song that plays once goes on in its file for this many frames of quiet after its
   tracks stop: tools/build_music.c records until they have been stopped that long. */
#define S3K_MUSIC_ONE_SHOT_TAIL 61u
/* TONGARA-EXTRAS: 1: the song a 1-up stopped fades back in, as the game's driver does
   (music_stream.c). 0: it comes back at full volume, as before. */
#ifndef S3K_MUSIC_FADE_IN
#define S3K_MUSIC_FADE_IN 1
#endif
/* TONGARA-EXTRAS: the frames before the 1-up's file ends at which the song it stopped is opened
   again (music_control.c). Both 1-up files end in the quiet before the driver's fade back (S&K 24
   frames, Sonic 3 17), so this cuts none of the jingle, and the disc's seek and the stream's fill
   fall in that quiet, as the console's song comes back at the end of it. 0: at the file's end. */
/* TONGARA-EXTRAS: 1: Angel Island's fire (BD, BE) plays from the effect store's loops like every
   other continuous effect, and aizloops.s3l is not read. 0: as before. */
#ifndef S3K_CONT_AIZ_FROM_STORE
#define S3K_CONT_AIZ_FROM_STORE 1
#endif
#ifndef S3K_MUSIC_ONE_UP_LEAD
#define S3K_MUSIC_ONE_UP_LEAD 16u
#endif
#ifndef S3K_MUSIC_CLOCK
#define S3K_MUSIC_CLOCK 1   /* TONGARA-EXTRAS: 0: a tempo switch maps by the loop lengths, as before */
#endif
#if S3K_MUSIC_CLOCK
/* TONGARA-EXTRAS: a song's clock (tools/build_music.c), so a switch between its tempos lands on the
   tick being heard, as far into it. The tracks move on a tick; the ticks come from the driver's own
   rules (src/smps.c), worked out here frame by frame:
   - TempoWait: each music update adds the song's tempo to the tempo counter; when the counter
     overflows, every track waits (no tick), otherwise the tracks move on (a tick).
   - cfSetTempo: a song can set a new tempo in its data, read as its tracks move on in an update;
     the updates after that one add the new tempo.
   - zTrackUpdLoop's end: with the speed-up on, each loop's end counts the speed-up timeout down;
     where it is already 0 it is set back to the speed-up and a second music update runs.
   - zVInt, once a frame (frame f begins at sample f * rate / 60): the sound effects' track loop,
     then the music update, whose track loop ends the same way.
   - A lost V-int: the Z80 takes its interrupt only in a short window (s3k_smps_vint), so one that
     comes while it is busy (a song's load, or other long work) is lost, and that frame runs
     nothing. Where that happens hangs on the Z80's own timing, so the tool finds those frames by
     running the driver, and the header lists them.
   The header holds where the rules start: the frame the song loaded in (96), the ticks it had at
   that frame's end (100), and the driver's tempo counter and speed-up timeout there (114, 115);
   the song's tempo (112) and the speed-up (113); how many frames the file covers (92; 88: 3 when
   it has a clock); 104 and 108: the loop's first tick and its length in ticks, the same stretch as
   the loop's samples; 116: how many frames lost their V-int, listed in order from 512, 2 bytes
   each; 120: how many tempo changes, listed in order from 768, 4 bytes each: the music update
   (counted from the load frame's end, from 1) whose tracks set it, times 256, plus the tempo. */
#define S3K_MUSIC_LOST_AT 512u
#define S3K_MUSIC_LOST 128u   /* the most lost V-ints a file may list */
#define S3K_MUSIC_TEMPOS_AT 768u
#define S3K_MUSIC_TEMPOS 32u  /* the most tempo changes a file may list */
typedef struct {
    uint32_t frames,load,ticks,join,period,lost_count,tempo_count;
    uint8_t tempo,speedup,counter,timeout;
    uint16_t lost[S3K_MUSIC_LOST];
    uint32_t tempos[S3K_MUSIC_TEMPOS];
} S3kMusicClock;
/* A header's clock; frames 0 when it has none (or it is not valid). */
static inline void s3k_music_clock(const uint8_t *h,size_t bytes,S3kMusicClock *c) {
    c->frames=0;
    if(bytes<116u||s3k_music_rd32(h+88)!=3u) return;
    uint32_t frames=s3k_music_rd32(h+92),load=s3k_music_rd32(h+96);
    uint32_t lost=s3k_music_rd32(h+116),tempos=s3k_music_rd32(h+120);
    if(load>=frames||!s3k_music_rd32(h+108)||lost>S3K_MUSIC_LOST||tempos>S3K_MUSIC_TEMPOS||bytes<S3K_MUSIC_TEMPOS_AT+4u*tempos) return;
    for(uint32_t i=0;i<tempos;i++) {
        c->tempos[i]=s3k_music_rd32(h+S3K_MUSIC_TEMPOS_AT+4u*i);
        if(c->tempos[i]<256u||(i&&c->tempos[i]>>8<=c->tempos[i-1u]>>8)) return;
    }
    for(uint32_t i=0;i<lost;i++) {
        c->lost[i]=(uint16_t)(h[S3K_MUSIC_LOST_AT+2u*i]|h[S3K_MUSIC_LOST_AT+2u*i+1u]<<8);
        if(c->lost[i]<=load||c->lost[i]>=frames||(i&&c->lost[i]<=c->lost[i-1u])) return;
    }
    c->lost_count=lost;c->tempo_count=tempos;c->load=load;c->ticks=s3k_music_rd32(h+100);c->join=s3k_music_rd32(h+104);c->period=s3k_music_rd32(h+108);
    c->tempo=h[112];c->speedup=h[113];c->counter=h[114];c->timeout=h[115];c->frames=frames;
}
/* The driver's tempo state, frame by frame after the song's load. */
typedef struct {uint32_t frame,ticks,next_lost,updates,next_tempo;uint8_t counter,timeout,tempo;} S3kMusicTempo;
/* A music update: TempoWait, 1 when the tracks move on; then any tempo they set. */
static inline unsigned s3k_music_tempo_wait(const S3kMusicClock *c,S3kMusicTempo *s) {
    unsigned sum=(unsigned)s->counter+s->tempo;s->counter=(uint8_t)sum;s->updates++;
    while(s->next_tempo<c->tempo_count&&c->tempos[s->next_tempo]>>8==s->updates) s->tempo=(uint8_t)c->tempos[s->next_tempo++];
    return sum<256u;
}
/* A track loop's end: the speed-up's second update, if its timeout has run out. That update's own
   track loop ends with the timeout just set to the speed-up, so it only counts it down. */
static inline unsigned s3k_music_loop_end(const S3kMusicClock *c,S3kMusicTempo *s) {
    if(!c->speedup) return 0;
    if(s->timeout) {s->timeout--;return 0;}
    s->timeout=c->speedup;
    unsigned ticks=s3k_music_tempo_wait(c,s);
    s->timeout--;
    return ticks;
}
/* zVInt: the sound effects' loop end, the music update, its loop end. The ticks this frame played. */
static inline unsigned s3k_music_frame(const S3kMusicClock *c,S3kMusicTempo *s) {
    if(s->next_lost<c->lost_count&&c->lost[s->next_lost]==s->frame) {s->next_lost++;s->frame++;return 0;}   /* its V-int lost */
    unsigned ticks=s3k_music_loop_end(c,s);
    ticks+=s3k_music_tempo_wait(c,s);
    ticks+=s3k_music_loop_end(c,s);
    s->frame++;s->ticks+=ticks;
    return ticks;
}
/* The state at the end of the song's load frame: frames before it play no tick. */
static inline void s3k_music_tempo_start(const S3kMusicClock *c,S3kMusicTempo *s) {
    s->frame=c->load+1u;s->ticks=c->ticks;s->next_lost=s->updates=s->next_tempo=0;
    s->counter=c->counter;s->timeout=c->timeout;s->tempo=c->tempo;
}
static inline uint32_t s3k_music_frame_sample(const S3kMusicInfo *m,uint32_t f) {return (uint32_t)((uint64_t)f*m->rate/60u);}
/* The first sample of tick t (its frame's end); past the clock: UINT32_MAX. */
static inline uint32_t s3k_music_tick_sample(const S3kMusicInfo *m,const S3kMusicClock *c,uint32_t t) {
    S3kMusicTempo s;s3k_music_tempo_start(c,&s);
    while(s.ticks<t) {
        if(s.frame>=c->frames) return UINT32_MAX;
        s3k_music_frame(c,&s);
    }
    return s3k_music_frame_sample(m,s.frame);
}
/* The tick heard at sample p (0: before the song's first); past the clock: UINT32_MAX. */
static inline uint32_t s3k_music_tick_at(const S3kMusicInfo *m,const S3kMusicClock *c,uint32_t p) {
    S3kMusicTempo s;s3k_music_tempo_start(c,&s);
    if(s3k_music_frame_sample(m,s.frame)>p) return 0;
    for(;;) {
        if(s.frame>=c->frames) return UINT32_MAX;
        if(s3k_music_frame_sample(m,s.frame+1u)>p) return s.ticks;
        s3k_music_frame(c,&s);
    }
}
/* A place in one tempo's file to the same place in the other's: the tick heard, as far into it.
   Each file's first pass holds every tick of its loop; a tick past the other's loop comes round a
   loop earlier. Without both clocks, by the loop lengths (s3k_music_map). */
static inline uint32_t s3k_music_map_clock(const S3kMusicInfo *old,const S3kMusicClock *oc,const S3kMusicInfo *next,const S3kMusicClock *nc,uint32_t p) {
    if(!oc->frames||!nc->frames) return s3k_music_map(old,next,p);
    p=s3k_music_position(old,p);
    uint32_t t=s3k_music_tick_at(old,oc,p);
    if(t==UINT32_MAX) return s3k_music_map(old,next,p);
    if(!t) return s3k_music_position(next,p);   /* before the song's first tick: the same sample */
    uint32_t u=t;
    if(next->loop&&u>=nc->join+nc->period) u=nc->join+(u-nc->join)%nc->period;
    uint32_t a=s3k_music_tick_sample(old,oc,t),b=s3k_music_tick_sample(old,oc,t+1u);
    uint32_t a2=s3k_music_tick_sample(next,nc,u),b2=s3k_music_tick_sample(next,nc,u+1u);
    if(a2==UINT32_MAX) return next->total;   /* a song played once, past its end there */
    uint64_t into=b!=UINT32_MAX&&b2!=UINT32_MAX&&b>a?(uint64_t)(p-a)*(b2-a2)/(b-a):0u;
    return s3k_music_position(next,a2+into);
}
#endif
/* A song in parts (tools/build_music.c): tracks whose loops never meet the others' play as parts
   of their own, each looping on its own, mixed as they play. The first part's header holds the
   count (52; 0 for one part) and the other parts' places in the file (56 on), on 2048-byte steps;
   each part there is laid out as a song of one part is, its offsets counted from its own header. */
#define S3K_MUSIC_PARTS 4u
typedef struct {uint32_t sample[S3K_MUSIC_PARTS];} S3kMusicPlace;   /* each part's place */
static inline unsigned s3k_music_parts(const uint8_t *h) {uint32_t n=s3k_music_rd32(h+52);return n?(unsigned)n:1u;}
static inline uint32_t s3k_music_part_at(const uint8_t *h,unsigned k) {return k?s3k_music_rd32(h+56u+4u*(k-1u)):0u;}
/* The bytes part k may take: to the next part, or to the file's end. 0: the places are not valid. */
static inline uint64_t s3k_music_part_size(const uint8_t *h,unsigned k,uint64_t file_size) {
    unsigned n=s3k_music_parts(h);
    if(n>S3K_MUSIC_PARTS||k>=n) return 0;
    uint64_t at=s3k_music_part_at(h,k),end=k+1u<n?s3k_music_part_at(h,k+1u):file_size;
    return at%2048u||end<=at||end>file_size?0:end-at;
}
/* A part whose tracks' volume moves the same step on every pass (Sonic 3's Data Select: FM5 ends
   each pass 2 quieter) holds that pass once. Its header gives how many times the pass plays (72; 0:
   no such part), where the rest of the part follows (76, counted from the part's own header, on a
   2048-byte step), and the gain of each of those passes (256 on, 65536 the same as recorded), as
   the console played them: the chip lifts quiet sound, so they are measured, not worked out. The
   rest is the passes as they play once the step no longer holds, laid out as a song of one part,
   with its own loop. */
#define S3K_MUSIC_PASSES 256u
typedef struct {uint32_t passes,tail;} S3kMusicRepeat;
static inline int s3k_music_repeat(const uint8_t *h,uint64_t part_size,S3kMusicRepeat *r) {
    r->passes=s3k_music_rd32(h+72);r->tail=s3k_music_rd32(h+76);
    if(!r->passes) return !r->tail;
    if(r->passes>S3K_MUSIC_PASSES||r->tail<2048u||r->tail%2048u||r->tail>=part_size) return 0;
    for(uint32_t j=0;j<r->passes;j++) if(s3k_music_rd32(h+256u+4u*j)>262144u) return 0;
    return 1;
}
/* The part as it plays, from its first pass (a) and the rest (b): the pass plays `passes` times
   after the intro, then the rest follows on, looping as its header says. 0: too long. */
static inline int s3k_music_unrolled(const S3kMusicInfo *a,const S3kMusicInfo *b,uint32_t passes,S3kMusicInfo *m) {
    uint64_t on=a->loop_start+(uint64_t)passes*(a->loop_end-a->loop_start);
    if(!a->loop||!b->loop||on+b->total>UINT32_MAX/4u) return 0;
    *m=*b;m->total=(uint32_t)(on+b->total);m->loop_start=(uint32_t)(on+b->loop_start);m->loop_end=(uint32_t)(on+b->loop_end);
    return 1;
}
#endif
