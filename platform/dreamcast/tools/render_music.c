/* Offline music renderer for the AICA pre-render pipeline (a PC tool, not KOS code).
 *
 * Runs the translated SMPS driver and the YM2612/PSG cores with no game logic at all: s3k_smps_init
 * performs the whole Z80 boot (both Kosinski driver streams, the default variables, zInitAudioDriver),
 * and a music request is a single write to the Z80 mailbox at 1C0Ah -- byte for byte what s3k_play_music
 * does on the 68k side. The PCM this writes is therefore the same audio the console produces for the same
 * track at the same rate, which makes it usable both as the source sample for the AICA offload and as the
 * A/B reference for any audio change.
 *
 *   render_music <rom> <out.pcm|out.wav> <frames> <music-id|-> [event]...
 *
 * Events, applied before the frame they name:
 *   music:<hex>@<frame>   queue a music request (the game's s3k_play_music)
 *   sfx:<hex>@<frame>     queue an SFX request (the channel-free choice s3k_play_sfx makes)
 *   tempo:<hex>@<frame>   write zTempoSpeedup (speed shoes)
 *
 * Environment:
 *   RENDER_RATE   output sample rate (default 32000, the console's AUDIO_RATE)
 *   RENDER_PAL    set the ROM's PAL flag (default NTSC)
 *   RENDER_ENTRY  id:bank:pointer (hex): point that song's driver entry at another place before it plays,
 *                 as src/dcrsdk_soundtrack.c does. Banks $83-$8A are the S3 1103 songs, compiled into main's
 *                 src/dcrsdk_music_assets.c (e.g. RENDER_ENTRY=07:83:8000 for its Carnival Night 1).
 *
 * Build (from platform/dreamcast):
 *   cc -O2 -std=gnu11 -w -fno-builtin-sincos -I../../include -o render_music.exe \
 *      tools/render_music.c $(ls src/*.c | grep -v /main.c) -lm
 */
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "s3k.h"
#include "s3k_host_audio.h"
#include "../live_audio.h"

/* The Z80 mailboxes, as the 68k side sees them (s3k_rom_symbols.h). */
#define Z80_RAM_SIZE 8192u
#define Z80_MUSIC   0x1c0au
#define Z80_SFX0    0x1c0bu
#define Z80_SFX1    0x1c0cu
#define Z80_TEMPO   0x1c08u
#define PAL_FLAG    0xffd8u

enum { EV_MUSIC, EV_SFX, EV_TEMPO };
typedef struct { unsigned frame,kind; uint8_t value; } Event;
#define MAX_EVENTS 256

static uint8_t rom[0x400000];
static uint8_t z80[Z80_RAM_SIZE];
static S3kMemory mem;
static S3kHostAudio audio;

static void wav_begin(FILE *f,unsigned rate)
{
    unsigned char h[44];
    memset(h,0,sizeof h);
    memcpy(h,"RIFF",4);memcpy(h+8,"WAVE",4);memcpy(h+12,"fmt ",4);memcpy(h+36,"data",4);
    h[16]=16;h[20]=1;h[22]=2;
    h[24]=(unsigned char)rate;h[25]=(unsigned char)(rate>>8);h[26]=(unsigned char)(rate>>16);h[27]=(unsigned char)(rate>>24);
    h[28]=(unsigned char)(rate*4);h[29]=(unsigned char)(rate*4>>8);h[30]=(unsigned char)(rate*4>>16);h[31]=(unsigned char)(rate*4>>24);
    h[32]=4;h[34]=16;
    fwrite(h,1,44,f);
}
static void wav_end(FILE *f)
{
    unsigned char b[4];unsigned long long d=(unsigned long long)ftell(f)-44,r=d+36;
    b[0]=(unsigned char)r;b[1]=(unsigned char)(r>>8);b[2]=(unsigned char)(r>>16);b[3]=(unsigned char)(r>>24);
    fseek(f,4,SEEK_SET);fwrite(b,1,4,f);
    b[0]=(unsigned char)d;b[1]=(unsigned char)(d>>8);b[2]=(unsigned char)(d>>16);b[3]=(unsigned char)(d>>24);
    fseek(f,40,SEEK_SET);fwrite(b,1,4,f);
    fclose(f);
}

/* s3k_play_sfx's channel choice: the request goes to SFX0 unless SFX0 already holds a different sound. */
static void queue_sfx(uint8_t value)
{
    uint8_t first=z80[Z80_SFX0];
    if (first!=value) z80[first?Z80_SFX1:Z80_SFX0]=value;
}

static int parse_event(const char *s,Event *e)
{
    const char *colon=strchr(s,':'),*at=strchr(s,'@');
    if (!colon || !at || colon>at) return 0;
    size_t klen=(size_t)(colon-s),vlen=(size_t)(at-colon-1);
    if (!klen || klen>=16 || !vlen || vlen>=32) return 0;
    char kind[16],value_text[32];
    memcpy(kind,s,klen);kind[klen]='\0';
    memcpy(value_text,colon+1,vlen);value_text[vlen]='\0';
    unsigned frame,value;
    if (sscanf(value_text,"%x",&value)!=1) return 0;
    if (sscanf(at+1,"%u",&frame)!=1) return 0;
    if (!strcmp(kind,"music")) e->kind=EV_MUSIC;
    else if (!strcmp(kind,"sfx")) e->kind=EV_SFX;
    else if (!strcmp(kind,"tempo")) e->kind=EV_TEMPO;
    else return 0;
    e->frame=frame;e->value=(uint8_t)value;
    return 1;
}

/* --mix: sum several takes into one, saturating. This is how the "pre-rendered music + SFX on top" side of
 * the ducking A/B is built: the music take and the SFX take are rendered separately (which is exactly what
 * the pre-render pipeline would ship) and then added, whereas the original driver lets the SFX take over a
 * music channel. */
static int mix_files(int argc,char **argv)
{
    if (argc<4) {fprintf(stderr,"usage: render_music --mix <out.pcm|out.wav> <in.pcm> [in.pcm ...]  (\"-in.pcm\" subtracts)\n");return 2;}
    unsigned rate=32000u;
    {const char *r=getenv("RENDER_RATE");if (r) rate=(unsigned)strtoul(r,0,0);}
    FILE *out=fopen(argv[2],"wb");
    if (!out) {fprintf(stderr,"out\n");return 1;}
    size_t len=strlen(argv[2]);
    int is_wav=len>4 && !strcmp(argv[2]+len-4,".wav");
    if (is_wav) wav_begin(out,rate);
    FILE *in[64];int inneg[64];unsigned nin=0;
    for (int i=3;i<argc && nin<64;i++) {
        const char *name=argv[i];int neg=0;
        if (*name=='-') {neg=1;name++;}          /* "-take.pcm" subtracts instead of adding */
        in[nin]=fopen(name,"rb");
        if (!in[nin]) {fprintf(stderr,"in %s\n",name);return 1;}
        inneg[nin]=neg;
        nin++;
    }
    static int32_t acc[4096];static int16_t inbuf[4096],outbuf[4096];
    unsigned long long written=0;
    for (;;) {
        size_t got=0;
        for (unsigned k=0;k<nin;k++) {
            size_t got_in=fread(inbuf,2,4096,in[k]);
            if (inneg[k]) for (size_t i=0;i<got_in;i++) acc[i]-=inbuf[i];
            else for (size_t i=0;i<got_in;i++) acc[i]+=inbuf[i];
            if (got_in>got) got=got_in;
        }
        if (!got) break;
        for (size_t i=0;i<got;i++) {
            int32_t v=acc[i];acc[i]=0;
            if (v>32767) v=32767; else if (v<-32768) v=-32768;
            outbuf[i]=(int16_t)v;
        }
        fwrite(outbuf,2,got,out);
        written+=got;
    }
    for (unsigned k=0;k<nin;k++) fclose(in[k]);
    if (is_wav) wav_end(out); else fclose(out);
    fprintf(stderr,"mixed %u takes -> %s: %llu samples/channel\n",nin,argv[2],written/2u);
    return 0;
}

/* --diff: compare two raw takes sample by sample. Used for the byte-identical audio rule (an optimisation has
 * to produce the same PCM) and to measure how far the pre-rendered side of the ducking A/B is from the
 * original driver's behaviour. */
static int diff_files(int argc,char **argv)
{
    if (argc<4) {fprintf(stderr,"usage: render_music --diff <a.pcm> <b.pcm>\n");return 2;}
    FILE *a=fopen(argv[2],"rb"),*b=fopen(argv[3],"rb");
    if (!a||!b) {fprintf(stderr,"open\n");return 1;}
    unsigned rate=32000u;
    {const char *r=getenv("RENDER_RATE");if (r) rate=(unsigned)strtoul(r,0,0);}
    static int16_t ba[4096],bb[4096];
    unsigned long long n=0,ndiff=0,first=~0ull;double sumsq=0.0;int maxd=0;
    double sec_sumsq=0.0;unsigned long long sec_n=0;
    for (;;) {
        size_t ra=fread(ba,2,4096,a),rb=fread(bb,2,4096,b);
        size_t r=ra<rb?ra:rb;
        if (!r) break;
        for (size_t i=0;i<r;i++) {
            int d=(int)ba[i]-(int)bb[i];
            sec_sumsq+=(double)d*(double)d;sec_n++;
            if (d) {
                ndiff++;
                if (first==~0ull) first=n+i;
                if (d<0) d=-d;
                if (d>maxd) maxd=d;
                sumsq+=(double)d*(double)d;
            }
            if (sec_n>=(unsigned long long)rate*2ull) {
                printf("  %5.2f s: rms_diff %.2f\n",(double)(n+i)/(2.0*(double)rate),sqrt(sec_sumsq/(double)sec_n));
                sec_sumsq=0.0;sec_n=0;
            }
        }
        n+=r;
        if (ra!=rb) {fprintf(stderr,"length mismatch\n");break;}
    }
    if (sec_n) printf("  %5.2f s: rms_diff %.2f (partial)\n",(double)n/(2.0*(double)rate),sqrt(sec_sumsq/(double)sec_n));
    fclose(a);fclose(b);
    printf("samples=%llu differing=%llu (%.4f%%) first=%llu rms_diff=%.3f max_diff=%d\n",
        n,ndiff,n?100.0*(double)ndiff/(double)n:0.0,first,sqrt(sumsq/(double)(n?n:1)),maxd);
    return 0;
}

/* --dcblock: one-pole high pass. The chip ladder model carries a DC offset that depends on which channels are
 * active, so summing two takes double-counts it; a real AICA sample would be DC-removed before ADPCM encoding
 * anyway (a constant wastes the codec's range). */
static int dcblock_file(int argc,char **argv)
{
    if (argc<4) {fprintf(stderr,"usage: render_music --dcblock <in.pcm> <out.pcm>\n");return 2;}
    FILE *in=fopen(argv[2],"rb"),*out=fopen(argv[3],"wb");
    if (!in||!out) {fprintf(stderr,"open\n");return 1;}
    static int16_t buf[4096];static double y[2],x1[2];
    unsigned long long n=0;
    for (;;) {
        size_t got=fread(buf,2,4096,in);
        if (!got) break;
        static int16_t obuf[4096];
        for (size_t i=0;i<got;i++) {
            unsigned ch=(unsigned)((n+i)&1u);
            double x=(double)buf[i];
            y[ch]=x-x1[ch]+0.9985*y[ch];x1[ch]=x;
            double v=y[ch];
            if (v>32767.0) v=32767.0; else if (v<-32768.0) v=-32768.0;
            obuf[i]=(int16_t)v;
        }
        fwrite(obuf,2,got,out);
        n+=got;
    }
    fclose(in);fclose(out);
    fprintf(stderr,"dc-blocked %s -> %s: %llu samples/channel\n",argv[2],argv[3],n/2u);
    return 0;
}

/* RENDER_TRACE: print the driver's active music and SFX tracks whenever the set changes. The music has nine
 * tracks (six FM at 1C40h + three PSG) and an SFX that needs an FM channel has to take one over, which is
 * exactly the behaviour a single pre-rendered music mix cannot reproduce. */
static int trace;
static void trace_tracks(unsigned frame)
{
    static unsigned prev_m=~0u,prev_s=~0u;
    unsigned m=0,s=0;
    for (unsigned i=0;i<9;i++) if (z80[0x1c40u+i*0x30u]&0x80u) m|=1u<<i;   /* zTracksStart, zTrack_len */
    for (unsigned i=0;i<7;i++) if (z80[0x1df0u+i*0x30u]&0x80u) s|=1u<<i;   /* zTracksSFXStart */
    if (m!=prev_m || s!=prev_s) {
        prev_m=m;prev_s=s;
        fprintf(stderr,"  frame %4u music %02X SFX %02X\n",frame,m,s);
    }
}

/* RENDER_LOOP: report each music track's sequence pointer when it jumps backwards, which is where the track
 * loops. The driver's LoopCounters field is not a counter (the Z80 code reuses it as an offset), so the data
 * pointer is the only reliable structural signal. */
static int looptrace;
static void trace_loop(unsigned frame)
{
    static uint16_t prev[9];static int init;
    for (unsigned i=0;i<9;i++) {
        uint8_t *t=z80+0x1c40u+i*0x30u;
        uint16_t p=(uint16_t)(t[0x03]|((uint16_t)t[0x04]<<8));
        if (init && p<prev[i] && (uint16_t)(prev[i]-p)>8u)
            fprintf(stderr,"  frame %5u track %u pointer %04X -> %04X duration %u saved %u\n",frame,i,prev[i],p,t[0x0b],t[0x0c]);
        prev[i]=p;
    }
    init=1;
}

/* RENDER_LOOPHASH: hash the nine music tracks' state every frame and count recurrences. A recurrence means the
 * song returned to a state it has been in before, i.e. a loop; a *sustained* run of matches at one delta is
 * the song's period in frames, which is what the AICA sample's loop points need. (The sequence pointers alone
 * only reveal the short per-pattern loops -- the drum track's pointer jumps every ~109 frames, while the song
 * itself is 3934 frames = 65.6 s.) */
static uint64_t lh_hash[16384];
static unsigned lh_frame[16384],lh_nseen;
static unsigned lh_count[8192];
static int lh_mode=1;
static void trace_loophash(unsigned frame)
{
    uint64_t h=1469598103934665603ull;                 /* FNV-1a */
    if (lh_mode==2) {
        /* Sequence position only: PlaybackControl + DataPointer of each track. The full-state hash also covers the
         * per-frame countdown timers (DurationTimeout 0x0B, NoteFillTimeout 0x1E, ModulationWait 0x24) and the
         * modulation value, so it only recurs when all nine tracks' timers happen to align -- which is why half
         * the tracks looked loopless. Position alone recurs exactly when every track returns to a place it has
         * been, i.e. the song loop. */
        for (unsigned i=0;i<9u;i++) {
            const uint8_t *t=z80+0x1c40u+i*0x30u;
            h^=t[0x00];h*=1099511628211ull;
            h^=t[0x03];h*=1099511628211ull;
            h^=t[0x04];h*=1099511628211ull;
        }
    } else {
        for (uint16_t a=0x1c40u;a<0x1df0u;a++) {h^=z80[a];h*=1099511628211ull;}
    }
    for (unsigned i=0;i<lh_nseen;i++) if (lh_hash[i]==h) {
        unsigned d=frame-lh_frame[i];
        if (d<8192u) lh_count[d]++;
        return;
    }
    if (lh_nseen<16384u) {lh_hash[lh_nseen]=h;lh_frame[lh_nseen]=frame;lh_nseen++;}
}
static void report_loops(void)
{
    /* A real song loop gives hundreds of consecutive matches; a hash collision gives one. */
    for (unsigned d=60u;d<8192u;d++) if (lh_count[d]>=30u)
        fprintf(stderr,"loop: delta %u frames = %.2f s (%u matches)\n",d,(double)d/60.0,lh_count[d]);
}

int main(int argc,char **argv)
{
    if (argc>=3 && !strcmp(argv[1],"--mix")) return mix_files(argc,argv);
    if (argc>=3 && !strcmp(argv[1],"--diff")) return diff_files(argc,argv);
    if (argc>=3 && !strcmp(argv[1],"--dcblock")) return dcblock_file(argc,argv);
    if (argc<5) {
        fprintf(stderr,"usage: render_music <rom> <out.pcm|out.wav> <frames> <music-id|-> [event]...\n"
                       "events: music:<hex>@<frame>  sfx:<hex>@<frame>  tempo:<hex>@<frame>\n");
        return 2;
    }
    const char *rom_path=argv[1],*out_path=argv[2];
    unsigned frames=(unsigned)strtoul(argv[3],0,0);
    unsigned rate=32000u;
    {const char *r=getenv("RENDER_RATE");if (r) rate=(unsigned)strtoul(r,0,0);}
    trace=getenv("RENDER_TRACE")!=0;
    looptrace=getenv("RENDER_LOOP")!=0;
    const char *lh=getenv("RENDER_LOOPHASH");
    int loophash=0;
    if (lh) {loophash=1;lh_mode=(lh[0]=='2')?2:1;}

    Event events[MAX_EVENTS];unsigned nevents=0;
    if (strcmp(argv[4],"-")) {
        if (nevents>=MAX_EVENTS) return 2;
        events[nevents].frame=0;events[nevents].kind=EV_MUSIC;
        events[nevents].value=(uint8_t)strtoul(argv[4],0,16);nevents++;
    }
    for (int i=5;i<argc;i++) {
        if (nevents>=MAX_EVENTS) {fprintf(stderr,"too many events\n");return 2;}
        if (!parse_event(argv[i],&events[nevents])) {fprintf(stderr,"bad event: %s\n",argv[i]);return 2;}
        nevents++;
    }

    FILE *f=fopen(rom_path,"rb");
    if (!f || fread(rom,1,sizeof rom,f)!=sizeof rom) {fprintf(stderr,"rom\n");return 1;}
    fclose(f);
    if (s3k_rom_open(&mem.rom,rom,sizeof rom)!=S3K_OK) {fprintf(stderr,"bad rom\n");return 1;}
    if (getenv("RENDER_PAL")) mem.ram[PAL_FLAG]=0x40;      /* Graphics_flags bit 6 */
#ifdef DCRSDK_MAIN_SOUND
    mem.edition_selected=1;                                /* main's sound: the DCRSDK Edition, so FM MIX plays SEPARATE */
#endif
    if (s3k_host_audio_init(&audio,&mem,z80,rate)!=S3K_OK) {fprintf(stderr,"driver boot failed\n");return 1;}

    {const char *e=getenv("RENDER_ENTRY");   /* id:bank:pointer, hex: point a song's driver entry elsewhere */
     if (e) {unsigned id,bank,ptr; if (sscanf(e,"%x:%x:%x",&id,&bank,&ptr)==3 && id>=1 && id<=0x33) {
        z80[0x0b65u+id-1u]=(uint8_t)bank; z80[0x1618u+(id-1u)*2u]=(uint8_t)ptr; z80[0x1619u+(id-1u)*2u]=(uint8_t)(ptr>>8);}}}
    FILE *out=NULL;                          /* "-" means survey only: no audio written */
    int is_wav=0;
    if (strcmp(out_path,"-")) {
        out=fopen(out_path,"wb");
        if (!out) {fprintf(stderr,"out\n");return 1;}
        size_t len=strlen(out_path);
        is_wav=len>4 && !strcmp(out_path+len-4,".wav");
        if (is_wav) wav_begin(out,rate);
    }

    static int16_t pcm[2*4096];
    unsigned long long total=0,nonzero=0;
    double sum=0.0;int peak=0;unsigned per_second=0;
    for (unsigned frame=0;frame<frames;frame++) {
        for (unsigned i=0;i<nevents;i++) if (events[i].frame==frame) {
            switch (events[i].kind) {
                case EV_MUSIC: z80[Z80_MUSIC]=events[i].value;break;
                case EV_SFX:   queue_sfx(events[i].value);break;
                case EV_TEMPO: z80[Z80_TEMPO]=events[i].value;break;
            }
        }
        unsigned n=0;
        if(getenv("RENDER_SFX_MASK")) s3k_audio_channel_mask=s3k_live_channels(&audio);
        S3kResult e=s3k_host_audio_frame(&audio,pcm,&n);
        if (e!=S3K_OK) {fprintf(stderr,"frame %u: %s\n",frame,s3k_result_string(e));return 1;}
        if (out) fwrite(pcm,2*2,n,out);
        if (trace) trace_tracks(frame);
        if (looptrace) trace_loop(frame);
        if (loophash) trace_loophash(frame);
        for (unsigned i=0;i<n*2u;i++) {
            int v=pcm[i];
            if (v) nonzero++;
            if (v>peak) peak=v; else if (-v>peak) peak=-v;
            sum+=(double)v*(double)v;
        }
        total+=n*2u;
        if (++per_second>=60u) {
            per_second=0;
            fprintf(stderr,"  %5.1f s: rms %.1f peak %d nonzero %.1f%%\n",
                (double)frame/60.0,total?sqrt(sum/total):0.0,peak,100.0*(double)nonzero/(double)total);
        }
    }
    if (out) { if (is_wav) wav_end(out); else fclose(out); }
    if (loophash) report_loops();
    fprintf(stderr,"wrote %s: %llu samples/channel, %u frames at %u Hz, peak %d, nonzero %.2f%%\n",
        out_path,total/2u,frames,rate,peak,100.0*(double)nonzero/(double)total);
    return peak?0:1;   /* a silent take means the driver never got the request */
}
