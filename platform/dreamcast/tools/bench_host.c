/* Host-side workload profiler for the Dreamcast port (runs on a PC, not on KOS).
 *
 * Runs the translated Level game mode headless for N frames and reports where time goes per 60 Hz frame:
 *   game   - translated game logic (everything s3k_level does between presents)
 *   hblank - s3k_host_hblank (mid-frame palette/scroll split)
 *   render - s3k_vdp_preview_scene_split (software scanline renderer, 8-bit indices)
 *   rgb    - per-pixel s3k_host_split_rgb palette lookup (what win32 does; a DC port would not)
 *   audio  - s3k_host_audio_frame (SMPS driver + YM2612 + PSG, 44.1 kHz)
 * A 200 MHz in-order SH-4 is roughly 15x (cache-friendly loops) to 40x (branchy, table-heavy code) slower than
 * one modern desktop core; treat the printed microseconds as a relative profile first and a range second.
 *
 *   cc -O2 -std=gnu11 -Iinclude -o bench tools/bench_host.c $(ls src/*.c | grep -v /main.c) -lm
 *   S3K_ZONE=0701 ./bench <rom> <frames> [option 1=Sonic 2=Tails 3=Knuckles] */
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "s3k.h"
#include "s3k_host_audio.h"
#include "s3k_rom_symbols.h"

static double now(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec*1e6+t.tv_nsec/1e3;}
static S3kHostIo io;static S3kHostAudio audio;static uint8_t indices[320*240];static uint8_t rgb[320*240*3];
static double t_hblank,t_render,t_rgb,t_audio,t_present_total,last_present;
static double t_z80,t_chips;            /* audio split: SMPS Z80 interpreter vs YM2612+PSG synthesis */
/* s3k_host_audio_frame() with the two halves timed apart. The work is the same; only the clock reads are new
 * (two per eight samples), so the split is real. The SMPS step is game-logic-like work that has to stay on the
 * SH-4; the chip synthesis is what an offload would have to replace. */
static S3kResult audio_frame_split(void){
    static int16_t pcm[2*800];
    S3kHostAudio *a=&audio;
    double want=(double)a->rate/60.0+a->carry;unsigned n=(unsigned)want;a->carry=want-(double)n;
    double acc=a->cycle_carry;
    unsigned i=0;
    while(i<n){
        unsigned end=i+8u<n?i+8u:n;
        double t=now();
        for(unsigned k=i;k<end;k++){
            acc+=a->cycles_per_sample;uint32_t c=(uint32_t)acc;acc-=(double)c;unsigned w;
            S3kResult e=s3k_smps_dac_cycles(&a->driver,c,&w);if(e!=S3K_OK)return e;
        }
        double t2=now();t_z80+=t2-t;
        for(unsigned k=i;k<end;k++)s3k_audio_mix_render(&a->mix,pcm+2u*k,1);
        t_chips+=now()-t2;
        i=end;
    }
    a->cycle_carry=acc;
    return s3k_smps_vint(&a->driver);
}
static unsigned frames,limit,max_frame_pending;static double worst_game=0,t_game_total;
static int do_audio=1,split_audio=0;static unsigned long long unmapped_hits;
static FILE *pcm_out;                   /* BENCH_PCM=file: dump the PCM so an optimisation can be A/B'd byte for byte */
static int pcm_wav;                     /* ...and if the name ends in .wav, put a 44-byte header on it: a bare .pcm
                                         * has no sample rate in it, so a player that guesses 22.05 kHz plays the
                                         * 44.1 kHz data at half speed. The audio bytes are identical either way. */
static void wav_begin(FILE *f)
{
    static const unsigned rate=44100;
    unsigned char h[44];unsigned long long r=0,d=0;
    memset(h,0,sizeof h);
    memcpy(h,"RIFF",4);memcpy(h+8,"WAVE",4);memcpy(h+12,"fmt ",4);memcpy(h+36,"data",4);
    h[16]=16;h[20]=1;h[22]=2;
    h[24]=(unsigned char)rate;h[25]=(unsigned char)(rate>>8);h[26]=(unsigned char)(rate>>16);h[27]=(unsigned char)(rate>>24);
    h[28]=(unsigned char)(rate*4);h[29]=(unsigned char)(rate*4>>8);h[30]=(unsigned char)(rate*4>>16);h[31]=(unsigned char)(rate*4>>24);
    h[32]=4;h[34]=16;
    (void)r;(void)d;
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
static S3kResult present(void *user,S3kVdp *v){
    (void)user;double a=now();
    if(last_present){double g=a-last_present;t_game_total+=g;if(g>worst_game)worst_game=g;}
    S3kRasterSplit split;unsigned w=0,h=0;
    double t0=now();S3kResult e=s3k_host_hblank(v,s3k_host_bus(),NULL,&split);if(e!=S3K_OK)return e;
    double t1=now();t_hblank+=t1-t0;
    e=s3k_vdp_preview_scene_split(v,&split,indices,sizeof indices,&w,&h);if(e!=S3K_OK)return e;
    double t2=now();t_render+=t2-t1;
    for(size_t i=0;i<(size_t)w*h;i++)s3k_host_split_rgb(v,&split,(unsigned)(i/w),indices[i],rgb+3*i);
    double t3=now();t_rgb+=t3-t2;
    if(do_audio){if(split_audio){e=audio_frame_split();if(e!=S3K_OK)return e;}else{int16_t pcm[2*800];unsigned n;e=s3k_host_audio_frame(&audio,pcm,&n);if(e!=S3K_OK)return e;if(pcm_out)fwrite(pcm,2*2,(size_t)n,pcm_out);}}
    double t4=now();t_audio+=t4-t3;
    io.pad[0]=(frames>120)?(uint8_t)(S3K_PAD_RIGHT|((frames/40)&1?S3K_PAD_A:0)):0;   /* run right, hop */
    last_present=now();t_present_total+=last_present-a;
    return ++frames>=limit?S3K_STOPPED:S3K_OK;
}
static S3kResult object_fallback(void *u,S3kMemory *m,uint32_t code,uint32_t *address,uint16_t *counter){
    (void)u;(void)counter;(void)m;(void)address;(void)code;unmapped_hits++;return S3K_UNMAPPED;
}
int main(int argc,char **argv){
    if(argc<3){fprintf(stderr,"usage: bench <rom 4MB> <frames> [option]\n");return 2;}
    static uint8_t rom[0x400000];FILE *f=fopen(argv[1],"rb");if(!f||fread(rom,1,sizeof rom,f)!=sizeof rom){fprintf(stderr,"rom\n");return 1;}fclose(f);
    limit=(unsigned)strtoul(argv[2],0,0);uint16_t option=argc>3?(uint16_t)strtoul(argv[3],0,0):1;
    if(getenv("BENCH_NO_AUDIO"))do_audio=0;
    if(getenv("BENCH_AUDIO_SPLIT"))split_audio=1;
    {const char *p=getenv("BENCH_PCM");if(p){pcm_out=fopen(p,"wb");size_t l=strlen(p);pcm_wav=pcm_out&&l>4&&strcmp(p+l-4,".wav")==0;if(pcm_wav)wav_begin(pcm_out);}}
    static S3kMemory m;static S3kVdp v;static S3kGameHost h;
    if(s3k_rom_open(&m.rom,rom,sizeof rom)!=S3K_OK){fprintf(stderr,"bad rom\n");return 1;}
    s3k_host_io_attach(&io,&m);
    const char *z=getenv("S3K_ZONE");
    if(s3k_host_cold_start_level(&v,&m,z?(uint16_t)strtoul(z,0,16):0,option)!=S3K_OK)return 1;
    if(s3k_host_audio_init(&audio,&m,io.z80,44100)!=S3K_OK)return 1;
    h.vdp=&v;h.bus=s3k_host_bus();h.object=object_fallback;h.present=present;
    double t0=now();S3kResult e=S3K_OK;while(e==S3K_OK)e=s3k_level(&h);double total=now()-t0;
    printf("result=%s frames=%u wall=%.1f ms (%.0f us/frame)\n",s3k_result_string(e),frames,total/1e3,total/frames);
    double n=frames?frames:1;
    printf("per frame us: game(logic)=%.0f hblank=%.0f render=%.0f rgb=%.0f audio=%.0f\n",
        (t_game_total)/n,t_hblank/n,t_render/n,t_rgb/n,t_audio/n);
    printf("worst logic frame: %.0f us   unmapped object hits: %llu\n",worst_game,unmapped_hits);
    if(split_audio)
        printf("audio split per frame: smps z80=%.0f us  chips(ym2612+psg)=%.0f us  (%.0f%% z80)\n",
            t_z80/n,t_chips/n,100.0*t_z80/(t_z80+t_chips));
    printf("budget at 60 Hz = 16667 us. SH-4 estimate (x15 .. x40): logic %.0f..%.0f  render %.0f..%.0f  audio %.0f..%.0f us/frame\n",
        t_game_total/n*15,t_game_total/n*40,t_render/n*15,t_render/n*40,t_audio/n*15,t_audio/n*40);
    printf("sizeof S3kMemory=%zu S3kVdp=%zu S3kHostAudio=%zu S3kGameHost=%zu\n",sizeof m,sizeof v,sizeof audio,sizeof h);
    if(pcm_out){if(pcm_wav)wav_end(pcm_out);else fclose(pcm_out);}
    return 0;
}
