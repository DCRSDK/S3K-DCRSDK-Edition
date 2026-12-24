/* Host oracle harness for the Dreamcast fast renderer (platform/dreamcast/fast_render.c).
 *
 *   compare fuzz  <cases> [seed]        synthetic VDP states
 *   compare level <rom> <frames>        real Angel Island Act 1 frames through the game loop
 *   compare replay <state-file>         one state written by an earlier fuzz mismatch
 *
 * Both renderers are handed the same Vdp/RasterSplit and must agree byte for byte,
 * including the shadow/highlight bits; on a mismatch the state is written to
 * compare-fail.bin so it can be replayed. The fuzz mode needs no ROM and is the
 * real net: it drives the scroll modes, plane sizes, window, split, S/H and
 * sprite paths independently of what the game happens to be doing.
 *
 * Build and run: hosttest/Makefile - "make -C hosttest fuzz" (no ROM needed) and "make -C hosttest level".
 */
#include "s3k.h"
#include "s3k_host_audio.h"
#include "fast_render.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define MAXW 320
#define MAXH 240
static uint8_t ref_pixels[MAXW*MAXH],fast_pixels[MAXW*MAXH];
static unsigned cases_run,rendered,failures;
static int verbose;
static double bench_ref,bench_fast;   /* seconds of CPU spent in each renderer (host indicator, not the SH-4) */
static double bench_audio;static int audio_ready;static S3kHostAudio harness_audio;

/* ---- state I/O -------------------------------------------------------------------------------------- */
static int save_state(const char *path,const S3kVdp *v,const S3kRasterSplit *split,int has_split) {
    FILE *f=fopen(path,"wb");if (!f) return 0;
    fwrite(v->registers,1,24,f);fwrite(v->vram,1,65536,f);fwrite(v->cram,1,128,f);fwrite(v->vsram,1,80,f);
    fputc(has_split,f);
    if (has_split) {fwrite(&split->line,2,1,f);fputc(split->sprite_split,f);
        fwrite(split->cram,1,128,f);fwrite(split->vsram,1,80,f);fwrite(split->sprites,1,640,f);}
    fclose(f);return 1;
}
static int load_state(const char *path,S3kVdp *v,S3kRasterSplit *split,int *has_split) {
    FILE *f=fopen(path,"rb");if (!f) return 0;
    int ok=fread(v->registers,1,24,f)==24&&fread(v->vram,1,65536,f)==65536&&
           fread(v->cram,1,128,f)==128&&fread(v->vsram,1,80,f)==80;
    int c=fgetc(f);*has_split=(c==1);ok=ok&&(c==0||c==1);
    if (ok&&*has_split) ok=fread(&split->line,2,1,f)==1&&(split->sprite_split=(uint8_t)fgetc(f),1)&&
                        fread(split->cram,1,128,f)==128&&fread(split->vsram,1,80,f)==80&&
                        fread(split->sprites,1,640,f)==640;
    fclose(f);return ok;
}
/* ---- comparison ------------------------------------------------------------------------------------- */
static int compare(const S3kVdp *v,const S3kRasterSplit *split,int has_split) {
    unsigned wa=0,ha=0,wb=0,hb=0;
    double t0=(double)clock();
    S3kResult ra=s3k_vdp_preview_scene_split(v,has_split?split:NULL,ref_pixels,sizeof ref_pixels,&wa,&ha);
    double t1=(double)clock();
    S3kResult rb=s3k_fast_scene_split(v,has_split?split:NULL,fast_pixels,sizeof fast_pixels,&wb,&hb);
    double t2=(double)clock();
    bench_ref+=(t1-t0)/CLOCKS_PER_SEC;bench_fast+=(t2-t1)/CLOCKS_PER_SEC;
    cases_run++;
    if (ra!=rb) {printf("MISMATCH status: reference=%d fast=%d\n",(int)ra,(int)rb);failures++;return 0;}
    if (ra!=S3K_OK) return 1;                                    /* both rejected it the same way */
    if (wa!=wb||ha!=hb) {printf("MISMATCH size: %ux%u vs %ux%u\n",wa,ha,wb,hb);failures++;return 0;}
    rendered++;
    size_t n=(size_t)wa*ha;unsigned diff=0;
    for (size_t i=0;i<n;i++) if (ref_pixels[i]!=fast_pixels[i]) {
        if (!diff) printf("MISMATCH first at x=%u y=%u: reference=%02X fast=%02X\n",
                          (unsigned)(i%wa),(unsigned)(i/wa),ref_pixels[i],fast_pixels[i]);
        diff++;
    }
    if (diff) {printf("  %u of %u bytes differ\n",diff,(unsigned)n);failures++;return 0;}
    return 1;
}
static void dump_summary(const S3kVdp *v,const S3kRasterSplit *split,int has_split) {
    printf("  regs:");
    for (unsigned i=0;i<24;i++) printf(" %02X",v->registers[i]);
    printf("\n  split=%d line=%u sprite_split=%u\n",has_split,has_split?split->line:0u,has_split?split->sprite_split:0u);
}
/* Host timing indicator only: the SH-4 ranks the same work differently, which is what the console-side profiler
 * (make PROF=1) is for. It is still the right way to see that the two renderers do different amounts of work. */
static void bench_report(unsigned frames) {
    if (!frames) return;
    printf("host render time: reference %.2f ms/frame, fast %.2f ms/frame (%.1fx cheaper)\n",
           bench_ref*1000.0/(double)frames,bench_fast*1000.0/(double)frames,bench_fast>0.0?bench_ref/bench_fast:0.0);
    if (audio_ready)
        printf("host audio time:  %.2f ms/frame (the same SMPS driver + YM2612 + PSG work the console does)\n",
               bench_audio*1000.0/(double)frames);
}
/* ---- fuzz ------------------------------------------------------------------------------------------- */
static uint32_t rng_state=1;
static uint32_t rnd(void) {rng_state^=rng_state<<13;rng_state^=rng_state>>17;rng_state^=rng_state<<5;return rng_state;}
/* A well-formed sprite chain 0 -> 1 -> ... -> n-1 -> 0 so both renderers walk the
 * whole table; the link lives in the low 7 bits of the entry's third byte and the
 * size in the second, exactly as the renderers read them. */
static void build_sat(uint8_t *vram,unsigned base,unsigned count,unsigned maxlen) {
    unsigned len=1u+rnd()%maxlen;if (len>count) len=count;
    for (unsigned i=0;i<count;i++) {
        uint8_t *e=vram+((base+i*8u)&65535u);
        for (unsigned k=0;k<8;k++) e[k]=(uint8_t)rnd();
        e[2]=(uint8_t)rnd();
        e[3]=(uint8_t)((i+1u<len)?(i+1u):0u);
    }
}
static void fuzz_case(void) {
    static S3kVdp v;static S3kRasterSplit split;
    memset(&v,0,sizeof v);memset(&split,0,sizeof split);
    for (unsigned i=0;i<24;i++) v.registers[i]=(uint8_t)rnd();
    static const unsigned cmode[3]={0u,2u,3u};
    unsigned hx=1u+(rnd()%2u);                                  /* 1 (H40) or 2 is invalid, so 1/3 */
    if (hx==2u) hx=(rnd()&1u)?0u:1u;
    unsigned vy=hx==0u?3u:(rnd()&1u);                           /* keep cells_x*cells_y <= 4096 */
    static const unsigned cells[4]={32u,64u,0u,128u};
    if (cells[hx]*cells[vy]>4096u) vy=0u;
    unsigned h40=(rnd()&3u)?1u:0u;
    v.registers[12]=(uint8_t)(h40|((rnd()&3u)?0u:8u));          /* bit 0 H40, bit 3 S/H, bits 1-2 clear */
    v.registers[16]=(uint8_t)(hx|(vy<<4));
    v.registers[11]=(uint8_t)(cmode[rnd()%3u]|((rnd()&1u)?4u:0u));
    v.registers[1]=(uint8_t)((rnd()&7u)?64u:0u);                /* display on most of the time */
    if (rnd()&7u) v.registers[1]|=8u;                           /* occasionally 240 lines */
    v.registers[2]=(uint8_t)((rnd()&7u)<<3);                    /* plane A base = (reg2&56)<<10 */
    v.registers[4]=(uint8_t)(rnd()&7u);
    v.registers[3]=(uint8_t)(rnd()&0x3fu);
    v.registers[5]=(uint8_t)(rnd()&127u);                       /* SAT base = (reg5&126/127)<<9 */
    v.registers[7]=(uint8_t)(rnd()&63u);                        /* backdrop colour */
    v.registers[13]=(uint8_t)(rnd()&63u);
    v.registers[17]=(uint8_t)rnd();
    v.registers[18]=(uint8_t)rnd();
    /* Random memory, then a scrape of structured content so the tile/nibble paths
     * are not all garbage, then a valid sprite chain at the real SAT base. */
    for (unsigned i=0;i<65536;i++) v.vram[i]=(uint8_t)rnd();
    if (rnd()&1u) memset(v.vram+(rnd()&0xff00u),0,0x100);
    for (unsigned i=0;i<128;i++) v.cram[i]=(uint8_t)rnd();
    for (unsigned i=0;i<80;i++) v.vsram[i]=(uint8_t)rnd();
    unsigned maximum=h40?80u:64u;
    unsigned sat_base=(unsigned)(v.registers[5]&(maximum==80u?126u:127u))<<9;
    build_sat(v.vram,sat_base,maximum,16u);
    int has_split=0;
    if (rnd()&1u) {                                             /* water H-int split */
        has_split=1;split.line=(uint16_t)(1u+rnd()%239u);split.sprite_split=(uint8_t)(rnd()&1u);
        for (unsigned i=0;i<128;i++) split.cram[i]=(uint8_t)rnd();
        for (unsigned i=0;i<80;i++) split.vsram[i]=(uint8_t)rnd();
        for (unsigned i=0;i<640;i++) split.sprites[i]=(uint8_t)rnd();
        build_sat(split.sprites,0,maximum,16u);
    }
    if (!compare(&v,has_split?&split:NULL,has_split)) {
        dump_summary(&v,has_split?&split:NULL,has_split);
        if (save_state("compare-fail.bin",&v,has_split?&split:NULL,has_split))
            printf("  state saved to compare-fail.bin (replay with: compare replay compare-fail.bin)\n");
    } else if (verbose) putchar('.');
}
/* ---- real level frames ------------------------------------------------------------------------------ */
static uint8_t level_z80[0x2000];
static uint8_t level_pad[2],level_th[2]={0x40,0x40};
static S3kResult level_read(void *user,uint32_t address,uint8_t *value) {
    (void)user;
    if (address==0xa10003||address==0xa10005) {
        unsigned port=address==0xa10005;uint8_t held=level_pad[port];
        if (level_th[port]&0x40) *value=(uint8_t)(0x40|(~held&0x3fu));
        else *value=(uint8_t)(((~held>>2)&0x30u)|(~held&0x03u));
        return S3K_OK;
    }
    if (address>=0xa00000&&address<0xa02000) {*value=level_z80[address-0xa00000];return S3K_OK;}
    if (address>=0xa10000&&address<0xa12000) {*value=0;return S3K_OK;}
    return S3K_UNMAPPED;
}
static S3kResult level_write(void *user,uint32_t address,uint8_t value) {
    (void)user;
    if (address>=0xa00000&&address<0xa02000) {level_z80[address-0xa00000]=value;return S3K_OK;}
    if (address==0xa10003||address==0xa10005) {level_th[address==0xa10005]=value;return S3K_OK;}
    if (address>=0xa10000&&address<0xa12000) return S3K_OK;
    return S3K_UNMAPPED;
}
static S3kResult level_bus(void *user,int stopped) {(void)user;(void)stopped;return S3K_OK;}
static S3kResult level_object(void *user,S3kMemory *m,uint32_t code,uint32_t *address,uint16_t *counter) {
    (void)user;(void)code;(void)counter;
    s3k_delete_sprite_if_not_in_range(m,*address);              /* keep the act runnable, like the console build */
    return S3K_OK;
}
typedef struct { const char *rom;unsigned frame,limit; } Run;
static S3kResult run_present(void *user,S3kVdp *v) {
    Run *r=user;S3kRasterSplit split;
    S3kResult e=s3k_host_hblank(v,s3k_host_bus(),NULL,&split);if (e!=S3K_OK) return e;
    if (audio_ready) {                                          /* same chip work the console does, timed for reference */
        static int16_t pcm[2*800];unsigned n=0;double a0=(double)clock();
        S3kResult ae=s3k_host_audio_frame(&harness_audio,pcm,&n);
        bench_audio+=((double)clock()-a0)/CLOCKS_PER_SEC;
        if (ae!=S3K_OK) {printf("  audio frame failed (%d); timing disabled\n",(int)ae);audio_ready=0;}
    }
    if (!compare(v,&split,1)) {
        char path[64];snprintf(path,sizeof path,"compare-fail-level-%04u.bin",r->frame);
        save_state(path,v,&split,1);printf("  state saved to %s\n",path);
    }
    if (++r->frame%120u==0) fprintf(stderr,"  frame %u (%u mismatches so far)\n",r->frame,failures);
    return r->frame>=r->limit?S3K_STOPPED:S3K_OK;
}
static int level(const char *rom_path,unsigned frames) {
    FILE *f=fopen(rom_path,"rb");if (!f) {perror(rom_path);return 1;}
    static uint8_t data[0x400000];
    size_t got=fread(data,1,sizeof data,f);fclose(f);
    if (got!=sizeof data) {fprintf(stderr,"expected a 4 MB lock-on ROM, got %u bytes\n",(unsigned)got);return 1;}
    S3kMemory *m=calloc(1,sizeof *m);S3kVdp *v=calloc(1,sizeof *v);S3kGameHost *h=calloc(1,sizeof *h);
    Run run={rom_path,0,frames};
    if (s3k_rom_open(&m->rom,data,sizeof data)!=S3K_OK) {fprintf(stderr,"not a recognised S3&K lock-on ROM\n");return 1;}
    m->io_read=level_read;m->io_write=level_write;
    if (s3k_host_cold_start_level(v,m,0,0)!=S3K_OK) {fprintf(stderr,"cold start failed\n");return 1;}
    audio_ready=(s3k_host_audio_init(&harness_audio,m,level_z80,32000)==S3K_OK);
    h->vdp=v;h->bus=level_bus;h->object=level_object;h->present=run_present;h->present_user=&run;
    S3kResult e=s3k_level(h);
    printf("level run: %u frames, %u cases, %u mismatches (%s)\n",run.frame,cases_run,failures,s3k_result_string(e));
    bench_report(run.frame);
    return failures?1:0;
}
/* ---- main ------------------------------------------------------------------------------------------- */
int main(int argc,char **argv) {
    if (argc>=2&&!strcmp(argv[1],"fuzz")) {
        unsigned n=argc>2?(unsigned)strtoul(argv[2],NULL,0):1000;
        unsigned seed=argc>3?(unsigned)strtoul(argv[3],NULL,0):1;
        verbose=getenv("VERBOSE")!=NULL;
        printf("fuzz: %u cases from seed %u\n",n,seed);
        for (unsigned i=0;i<n;i++) {rng_state=seed+i*2654435761u;if (!rng_state) rng_state=1;fuzz_case();}
        if (verbose) putchar('\n');
        printf("fuzz: %u cases, %u rendered, %u mismatches\n",cases_run,rendered,failures);
        bench_report(rendered);
        return failures?1:0;
    }
    if (argc>=2&&!strcmp(argv[1],"replay")) {
        if (argc<3) {fprintf(stderr,"replay <state-file>\n");return 2;}
        static S3kVdp v;static S3kRasterSplit split;int has_split=0;
        if (!load_state(argv[2],&v,&split,&has_split)) {fprintf(stderr,"cannot read %s\n",argv[2]);return 2;}
        int ok=compare(&v,has_split?&split:NULL,has_split);
        if (!ok) dump_summary(&v,has_split?&split:NULL,has_split);
        printf("replay: %s\n",ok?"match":"MISMATCH");
        return ok?0:1;
    }
    if (argc>=3&&!strcmp(argv[1],"level")) {
        verbose=1;
        return level(argv[2],argc>3?(unsigned)strtoul(argv[3],NULL,0):600);
    }
    fprintf(stderr,"usage: compare fuzz <cases> [seed]\n       compare level <rom> <frames>\n       compare replay <state-file>\n");
    return 2;
}
