/* Host converter linked to the installed KOS wav2adpcm codec object.
   Codec attribution/license remain in the SDK; no codec source is vendored.
   Every 2048-frame block saves its predictor state for exact seeks/loops. */
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include "../music_format.h"
#include "../music_adpcm.h"
extern void s3k_encode_state(uint8_t *,int16_t *,size_t,int16_t *,int16_t *);
extern void s3k_reference_state(int16_t *,uint8_t *,size_t,int16_t,int16_t);
static void put32(uint8_t *p,unsigned v){for(unsigned b=0;b<4;b++)p[b]=(uint8_t)(v>>(b*8));}
#define LOOKAHEAD 1   /* TONGARA-EXTRAS: the look-ahead encoder (0: the SDK's encoder, as before) */
#if LOOKAHEAD
/* TONGARA-EXTRAS: the look-ahead encoder. The SDK's picks each sample's nibble on its own; this keeps the 16
   best decoder states (least summed squared error so far, one path per distinct state) at every sample and
   picks the best path at the block's end, about 1.8 dB less noise at the same size. The decoder is
   s3k_music_decode_block's step exactly, and each block is still checked against the SDK's decoder below. */
#define BEAM 16
typedef struct {int h,s;uint64_t e;} BeamPath;
typedef struct {int h,s;uint64_t e;int from,n;} BeamCandidate;
#ifndef FAST_BEAM
#define FAST_BEAM 1   /* the best 16 kept as they come, with no table or sort: the same files, several times faster (0: as before) */
#endif
#if FAST_BEAM
/* One sample's step of the search below, with the same choices in the same order. The paths come best first and an error
   only grows, so once a path's is past the 16th best so far, nothing from it or from those after it can be kept. Where
   two errors are equal, the search below takes the one first in its table, and its sort moves what it swaps: place
   follows that. Returns 0, for the search below to do the sample, where the table's places can't be told. */
#define BEAM_MOST 48
static int beam_step(BeamPath *paths,int *np,int x,uint8_t *from,uint8_t *nibble) {
    static const int kind[8]={0,0,0,0,1,2,3,4};static const unsigned scale[5]={230,307,409,512,614};
    int delta[BEAM][8],size[BEAM][5],reach=0;
    BeamCandidate best[BEAM_MOST+1];int nb=0,ties=0;
    for(int p=0;p<*np;p++) {
        const int step=paths[p].s,h0=paths[p].h;const uint64_t e0=paths[p].e;
        if(nb>=BEAM&&e0>best[BEAM-1].e)break;
        for(int n=0;n<8;n++){int d=((2*n+1)*step)>>3;delta[p][n]=d>32767?32767:d;}
        for(int k=0;k<5;k++){int st=(int)(scale[k]*(unsigned)step)>>8;size[p][k]=st<127?127:st>24576?24576:st;}
        if(h0+delta[p][7]>32767||h0-delta[p][7]< -32768)return 0;
        reach=p+1;
        for(int n=0;n<16;n++) {
            const int h=h0+((n&8)?-delta[p][n&7]:delta[p][n&7]);
            const int64_t d=h-x;const uint64_t e=e0+(uint64_t)(d*d);
            if(nb>=BEAM&&e>best[BEAM-1].e)continue;
            const int st=size[p][kind[n&7]];
            int k=0;while(k<nb&&!(best[k].h==h&&best[k].s==st))k++;
            if(k<nb) {if(best[k].e<=e)continue;}   /* one path per decoder state: the better one kept */
            else {if(nb==BEAM_MOST)return 0;nb++;}
            while(k>0&&best[k-1].e>e){best[k]=best[k-1];k--;}
            best[k].h=h;best[k].s=st;best[k].e=e;best[k].from=p;best[k].n=n;
            while(nb>BEAM&&best[nb-1].e>best[BEAM-1].e)nb--;
        }
    }
    const int keep=nb<BEAM?nb:BEAM;
    for(int k=1;k<nb;k++)ties|=best[k].e==best[k-1].e;
    int order[BEAM];
    if(!ties)for(int a=0;a<keep;a++)order[a]=a;
    else {
        int place[BEAM_MOST];   /* where each state was first met: 16 to a path */
        for(int k=0;k<nb;k++) {
            place[k]=best[k].from*16+best[k].n;
            for(int p=0;p<best[k].from&&p<reach;p++) {
                const int d=best[k].h-paths[p].h,m=d<0?-d:d;int found=-1;
                for(int n=0;n<8;n++)if(delta[p][n]==m&&size[p][kind[n]]==best[k].s){found=n;break;}
                if(found>=0){place[k]=p*16+found+(d<0?8:0);break;}
            }
        }
        for(int a=0;a<keep;a++) {
            int b=-1,at=-1;
            for(int k=0;k<nb;k++) {
                if(place[k]<a)continue;
                if(place[k]==a)at=k;
                if(b<0||(best[k].e==best[b].e&&place[k]<place[b]))b=k;   /* (they are in order of error) */
            }
            if(at>=0&&at!=b)place[at]=place[b];
            place[b]=-1;order[a]=b;
        }
    }
    for(int a=0;a<keep;a++) {
        const BeamCandidate *w=&best[order[a]];
        paths[a].h=w->h;paths[a].s=w->s;paths[a].e=w->e;from[a]=(uint8_t)w->from;nibble[a]=(uint8_t)w->n;
    }
    *np=keep;return 1;
}
#endif
static void beam_encode(uint8_t *out,const int16_t *x,int16_t *hist,int16_t *size) {
    static const unsigned scale[8]={230,230,230,230,307,409,512,614};
    static uint8_t back_from[2048][BEAM],back_n[2048][BEAM];
    static unsigned tag[1024],gen;static int slot_of[1024];
    static BeamPath paths[BEAM];static BeamCandidate c[BEAM*16];
    int np=1;paths[0].h=*hist;paths[0].s=*size;paths[0].e=0;
    for(unsigned i=0;i<2048;i++) {
#if FAST_BEAM
        if(beam_step(paths,&np,x[i],back_from[i],back_n[i]))continue;
#endif
        int nc=0;gen++;
        for(int p=0;p<np;p++) for(int n=0;n<16;n++) {
            int step=paths[p].s,delta=((2*(n&7)+1)*step)>>3;if(delta>32767)delta=32767;
            int h=paths[p].h+((n&8)?-delta:delta);if(h>32767)h=32767;if(h< -32768)h=-32768;
            int st=(int)(scale[n&7]*(unsigned)step)>>8;if(st<127)st=127;if(st>24576)st=24576;
            int64_t d=h-x[i];uint64_t e=paths[p].e+(uint64_t)(d*d);
            unsigned slot=((unsigned)h*2654435761u^(unsigned)st*40503u)&1023u;int k;
            for(;;) {   /* one path per decoder state: the better one kept */
                if(tag[slot]!=gen){tag[slot]=gen;k=nc;slot_of[slot]=nc;break;}
                k=slot_of[slot];if(c[k].h==h&&c[k].s==st)break;slot=(slot+1u)&1023u;
            }
            if(k<nc){if(e<c[k].e){c[k].e=e;c[k].from=p;c[k].n=n;}continue;}
            c[nc].h=h;c[nc].s=st;c[nc].e=e;c[nc].from=p;c[nc].n=n;nc++;
        }
        int keep=nc<BEAM?nc:BEAM;
        for(int a=0;a<keep;a++) {int b=a;for(int k=a+1;k<nc;k++)if(c[k].e<c[b].e)b=k;if(b!=a){BeamCandidate t=c[a];c[a]=c[b];c[b]=t;}}
        for(int a=0;a<keep;a++) {paths[a].h=c[a].h;paths[a].s=c[a].s;paths[a].e=c[a].e;back_from[i][a]=(uint8_t)c[a].from;back_n[i][a]=(uint8_t)c[a].n;}
        np=keep;
    }
    uint8_t nib[2048];int slot=0;
    for(int i=2047;i>=0;i--){nib[i]=back_n[i][slot];slot=back_from[i][slot];}
    for(unsigned i=0;i<1024;i++)out[i]=(uint8_t)(nib[2*i]|(nib[2*i+1]<<4));
    *hist=(int16_t)paths[0].h;*size=(int16_t)paths[0].s;
}
#endif
/* TONGARA-EXTRAS: a song in parts (music_format.h) has each part converted the same way, laid
   out as tools/build_music.c lays it out, with the first header's places for the others made new;
   a part that repeats one pass has the rest after it converted too. */
typedef struct {uint64_t signal,error;unsigned max_error,loop_delta;} Stats;
static int convert_part(FILE *in,uint8_t h[2048],FILE *out,Stats *s) {
    if(memcmp(h,"S3P2",4)||s3k_music_rd32(h+36)!=16)return 2;
    unsigned total=s3k_music_rd32(h+8),channels=s3k_music_rd32(h+32);   /* one channel: a part's (music_format.h) */
    if(channels!=1&&channels!=2)return 2;
    unsigned blocks=(total+2047u)/2048u,bytes=1024u*channels;
    uint8_t *seeds=malloc(blocks*8u);if(!seeds)return 2;
    int16_t history[2]={0,0},step[2]={127,127};
    memcpy(h,"S3A4",4);put32(h+36,4);put32(h+40,bytes);
    put32(h+44,2048u+blocks*bytes);put32(h+48,blocks*8u);
    if(fwrite(h,1,2048,out)!=2048)return 2;
    int16_t stereo[4096],channel[2048],reference[2048],decoded[4096];uint8_t packed[2048];
    uint64_t signal=0,error=0;unsigned max_error=0;
    int loop_first[2]={0,0},loop_last[2]={0,0};
    unsigned loop_start=s3k_music_rd32(h+12),loop_end=s3k_music_rd32(h+16);
    for(unsigned first=0;first<total;first+=2048u) {
        unsigned n=total-first;if(n>2048u)n=2048u;
        memset(stereo,0,sizeof stereo);
        if(channels==2&&fread(stereo,4,n,in)!=n)return 2;
        if(channels==1) {   /* the one channel in both halves of the block's work, the first kept */
            if(fread(channel,2,n,in)!=n)return 2;
            for(unsigned i=0;i<n;i++)stereo[2*i]=stereo[2*i+1]=channel[i];
        }
        uint8_t *seed=seeds+(first/2048u)*8u;
        for(unsigned ch=0;ch<channels;ch++) {
            seed[ch*4]=(uint8_t)history[ch];seed[ch*4+1]=(uint8_t)((uint16_t)history[ch]>>8);
            seed[ch*4+2]=(uint8_t)step[ch];seed[ch*4+3]=(uint8_t)((uint16_t)step[ch]>>8);
            for(unsigned i=0;i<2048;i++)channel[i]=stereo[2*i+ch];
#if LOOKAHEAD
            beam_encode(packed+ch*1024u,channel,&history[ch],&step[ch]);   /* TONGARA-EXTRAS */
#else
            s3k_encode_state(packed+ch*1024u,channel,sizeof channel,&history[ch],&step[ch]);
#endif
        }
        if(channels==1)memcpy(seed+4,seed,4);   /* its checkpoint, twice: each is checked */
        /* Verify the runtime decoder against the SDK's independent decoder. */
        if(channels==1)s3k_music_decode_mono(packed,seed,decoded);
        else s3k_music_decode_block(packed,seed,decoded);
        for(unsigned ch=0;ch<channels;ch++) {
            int16_t hist=(int16_t)(seed[ch*4]|((unsigned)seed[ch*4+1]<<8));
            int16_t st=(int16_t)(seed[ch*4+2]|((unsigned)seed[ch*4+3]<<8));
            s3k_reference_state(reference,packed+ch*1024u,1024,hist,st);
            for(unsigned i=0;i<2048;i++)if(reference[i]!=decoded[2*i+ch])return 3;
        }
        for(unsigned i=0;i<n;i++)for(unsigned ch=0;ch<2;ch++) {
            int v=stereo[2*i+ch],diff=decoded[2*i+ch]-v;
            signal+=(uint64_t)((int64_t)v*v);error+=(uint64_t)((int64_t)diff*diff);
            unsigned magnitude=(unsigned)abs(diff);if(magnitude>max_error)max_error=magnitude;
            if(first+i==loop_start)loop_first[ch]=decoded[2*i+ch];
            if(first+i+1==loop_end)loop_last[ch]=decoded[2*i+ch];
        }
        if(fwrite(packed,1,bytes,out)!=bytes)return 2;
    }
    if(fwrite(seeds,8,blocks,out)!=blocks)return 2;
    free(seeds);
    unsigned delta=(unsigned)abs(loop_first[0]-loop_last[0]),right=(unsigned)abs(loop_first[1]-loop_last[1]);
    s->signal+=signal;s->error+=error;
    if(max_error>s->max_error)s->max_error=max_error;
    if(delta>s->loop_delta)s->loop_delta=delta;
    if(right>s->loop_delta)s->loop_delta=right;
    return 0;
}

int main(int argc,char **argv) {
    if(argc!=3)return 2;
    FILE *in=fopen(argv[1],"rb");if(!in)return 2;
    uint8_t first[2048];if(fread(first,1,sizeof first,in)!=sizeof first)return 2;
    unsigned parts=s3k_music_parts(first);if(parts>S3K_MUSIC_PARTS)return 2;
    FILE *out=fopen(argv[2],"wb");if(!out)return 2;
    Stats stats={0,0,0,0};uint8_t places[4u*S3K_MUSIC_PARTS];
    for(unsigned k=0;k<parts;k++) {
        uint8_t h[2048];long at=ftell(out);
        while(at%2048){if(fputc(0,out)==EOF)return 2;at++;}
        put32(places+4u*k,(unsigned)at);
        uint32_t from=s3k_music_part_at(first,k);
        if(fseek(in,(long)from,SEEK_SET)||fread(h,1,sizeof h,in)!=sizeof h)return 2;
        uint32_t tail=s3k_music_rd32(h+72)?s3k_music_rd32(h+76):0u;   /* the rest after a repeated pass */
        int r=convert_part(in,h,out,&stats);if(r)return r;
        if(tail) {   /* laid out the same way after the pass, its place in the part's header made new */
            long here=ftell(out);
            while(here%2048){if(fputc(0,out)==EOF)return 2;here++;}
            uint8_t place[4];put32(place,(unsigned)(here-at));
            if(fseek(in,(long)(from+tail),SEEK_SET)||fread(h,1,sizeof h,in)!=sizeof h)return 2;
            r=convert_part(in,h,out,&stats);if(r)return r;
            if(fseek(out,at+76,SEEK_SET)||fwrite(place,1,4,out)!=4||fseek(out,0,SEEK_END))return 2;
        }
    }
    if(parts>1&&(fseek(out,56,SEEK_SET)||fwrite(places+4,4,parts-1u,out)!=parts-1u))return 2;
    fclose(in);if(fclose(out))return 2;
    printf("{\"signal\":%llu,\"error\":%llu,\"max_error\":%u,\"loop_delta\":%u}\n",(unsigned long long)stats.signal,(unsigned long long)stats.error,stats.max_error,stats.loop_delta);
    return 0;
}
