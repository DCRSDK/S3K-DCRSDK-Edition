/* Render isolated, single-track finite effects with the actual Sonic driver.
   Dynamic spindash and continuous effects are deliberately not fixed recordings. */
#define main unused_render_main
#include "render_music.c"
#undef main
#ifdef DCRSDK_MAIN_SOUND
#include "s3k_psg.h"
#include "s3k_ym2612_exact.h"
#define SETTLE_FRAMES 30u   /* main's DC blocker settles from power on well within this */
#endif
static unsigned fm_mask=63u,psg_mask=15u;
#ifndef DCRSDK_MAIN_SOUND
static void stem_ym(void *u,unsigned part,uint8_t reg,uint8_t value) {
    s3k_audio_mix_ym_write(u,part,reg,value);s3k_audio_channel_mask=fm_mask;
}
static void stem_psg(void *u,uint8_t value) {
    S3kAudioMix *m=u;s3k_audio_mix_psg_write(m,value);
    for(unsigned i=0;i<4;i++)if(!(psg_mask&(1u<<i)))m->psg.atten[i]=15;
}
#endif
int main(int argc,char **argv) {
    if(argc<4||argc>7)return 2;
    int stem=argc>=5?atoi(argv[4]):-1;
    unsigned id=(unsigned)strtoul(argv[3],0,16),rate=argc>=6?(unsigned)atoi(argv[5]):32000;
    int spin=argc==7?atoi(argv[6]):-1;
    if(spin>16||spin< -1)return 2;
    if(rate<8000||rate>32000)return 2;
    if(id<0x33||id>=0xe0||id==0xdc)return 3;
    FILE *f=fopen(argv[1],"rb");if(!f)return 2;
    if(fread(rom,1,sizeof rom,f)!=sizeof rom)return 2;fclose(f);
#ifdef DCRSDK_MAIN_SOUND
    mem.edition_selected=1;   /* main's sound: the DCRSDK Edition, so FM MIX plays SEPARATE */
#endif
    if(s3k_rom_open(&mem.rom,rom,sizeof rom)!=S3K_OK||s3k_host_audio_init(&audio,&mem,z80,rate)!=S3K_OK)return 2;
    static int16_t take[32000*8*2];unsigned used=0,mask=0,tracks=0,had=0,last=0;
#ifdef DCRSDK_MAIN_SOUND
    /* Settled, as the game always is by then, so the stems add up to the whole effect. */
    for(unsigned i=0;i<SETTLE_FRAMES;i++){unsigned n;if(s3k_host_audio_frame(&audio,take,&n)!=S3K_OK)return 2;}
#endif
    z80[Z80_SFX0]=(uint8_t)id;
    unsigned spin_seen=0,spin_next=0,spin_reset=0,spin_rise=~0u;
    if(spin>=0)z80[0x1c27]=(uint8_t)spin;
    for(unsigned frame=0;frame<480;frame++) {
        unsigned n;if(s3k_host_audio_frame(&audio,take+2*used,&n)!=S3K_OK)return 2;
        used+=n;unsigned active=0;
        if(spin>=0) {
            unsigned rev=z80[0x1c27];
            if(rev>(unsigned)spin&&spin_rise==~0u)spin_rise=frame;
            if(rev>spin_next)spin_next=rev;
            if(spin_seen&&!rev&&!spin_reset)spin_reset=frame;
            if(rev)spin_seen=1;
        }
        for(unsigned i=0;i<7;i++)if(z80[0x1df0+48*i]&128u){active|=1u<<i;}
        if(frame==0){
            mask=active;for(unsigned i=0;i<7;i++)tracks+=(active>>i)&1u;
            printf("%u 0 %u 128\n",id,mask);
            if((stem<0&&tracks!=1)||id>=0xbc||(id==0xab&&spin<0))return 3;
            if(stem==7)tracks=1; /* Full stereo reference for the stem regression. */
            if(stem>=0&&stem<7) {
                if(stem>=7||!(mask&(1u<<stem)))return 3;
                unsigned vc=z80[0x1df1+48u*(unsigned)stem];
                fm_mask=psg_mask=0;
                if(vc&128u) {unsigned ch=(vc>>5)&3u;psg_mask=ch==2?12u:1u<<ch;}
                else fm_mask=1u<<((vc&3u)+((vc&4u)?3u:0u));
#ifdef DCRSDK_MAIN_SOUND
                s3k_stem_fm_mask=fm_mask;s3k_stem_psg_mask=psg_mask;   /* main's chip and PSG leave the others out */
#else
                s3k_audio_channel_mask=fm_mask;
                audio.driver.out.ym_write=stem_ym;audio.driver.out.psg_write=stem_psg;
#endif
                mask=1u<<stem;tracks=1;
            }
        }
        if(active){had=1;last=frame;}
        if(had&&!active&&frame>last+120u)break;
        if(frame==479)return 3;
    }
    if(tracks!=1)return 3;
    int base[2]={take[2*(used-1)],take[2*(used-1)+1]};
    if(stem==7) {
        f=fopen(argv[2],"wb");if(!f)return 2;
        for(unsigned i=533;i<used;i++)for(unsigned ch=0;ch<2;ch++) {
            int v=take[2*i+ch]-base[ch];int16_t s=(int16_t)(v>32767?32767:v< -32768?-32768:v);fwrite(&s,2,1,f);
        }
        fclose(f);return 0;
    }
    unsigned first=used,end=0;uint64_t energy[2]={0};int mono=1;
    for(unsigned i=0;i<used;i++) {
        int l=take[2*i]-base[0],r=take[2*i+1]-base[1];
        if(l!=r)mono=0;
        energy[0]+=(uint64_t)((int64_t)l*l);energy[1]+=(uint64_t)((int64_t)r*r);
        if(abs(l)>1||abs(r)>1){if(first==used)first=i;end=i+1;}
    }
    if(!end)return 3;
    /* Stems retain rests and delays relative to the common request boundary. */
    if(stem>=0)first=rate/60u;
    unsigned channel=energy[1]>energy[0],pan=128;
    if(!mono){
        uint64_t low=energy[!channel],high=energy[channel];
        if(low*100u>high){fprintf(stderr,"stereo %02x L=%llu R=%llu\n",id,(unsigned long long)energy[0],(unsigned long long)energy[1]);return 3;}
        pan=channel?255:0;
    }
    end+=rate/200u;if(end>used)end=used;
    unsigned length=(end-first+63u)&~63u;
    if(length>65535u){fprintf(stderr,"long %02x %u samples\n",id,length);return 3;} /* AICA channel length is bounded. */
    f=fopen(argv[2],"wb");if(!f)return 2;
    /* Standard mono PCM WAV for the SDK's wav2adpcm utility. */
    uint8_t h[44]={0};memcpy(h,"RIFF",4);memcpy(h+8,"WAVEfmt ",8);memcpy(h+36,"data",4);
    unsigned fields[][2]={{4,36+length*2},{16,16},{24,rate},{28,rate*2},{40,length*2}};
    for(unsigned j=0;j<5;j++)for(unsigned b=0;b<4;b++)h[fields[j][0]+b]=(uint8_t)(fields[j][1]>>(8*b));
    h[20]=1;h[22]=1;h[32]=2;h[34]=16;fwrite(h,1,44,f);
    for(unsigned i=0;i<length;i++) {
        int v=first+i<end?take[2*(first+i)+channel]-base[channel]:0;
        /* Remove the final low-level FM/PSG discontinuity without changing
           the onset, sample length, or the SMPS rev/reset metadata. */
        unsigned tail=(id==0xabu&&spin>=0)?rate/50u:rate/500u;
        if(tail&&i+tail>=length)v=(int)((int64_t)v*(length-1u-i)/tail);
        int16_t s=(int16_t)(v>32767?32767:v< -32768?-32768:v);fwrite(&s,2,1,f);
    }
    fclose(f);
    if(spin>=0)printf("SPIN %d %u %u %u\n",spin,spin_next,spin_reset,spin_rise);
    printf("%u %u %u %u\n",id,length,mask,pan);return 0;
}
