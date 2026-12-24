/* Compare actual project YM output with the kit's source synth before any
 * bank fitting/PCM8/loop decimation. Pitch is measured separately in Python. */
#include "s3k_audio_mix.h"
#include "chaotix-aica-fm-kit-perf86/reference/src/fm.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef struct {ChaotixFmInstrument instrument;unsigned octave,group,first,root,min,max,observations,last;} Zone;
_Static_assert(sizeof(Zone)==80,"inventory ABI");
static void project_note(S3kAudioMix *a,const Zone *z) {
    static const unsigned slots[4]={0,2,1,3};
    s3k_audio_mix_init(a,44100);
    for(unsigned i=0;i<4;i++) {
        const ChaotixFmOperator *p=&z->instrument.operators[i];unsigned n=4*slots[i];
        s3k_audio_mix_ym_write(a,0,(uint8_t)(0x30+n),(uint8_t)((p->detune<<4)|p->multiple));
        s3k_audio_mix_ym_write(a,0,(uint8_t)(0x40+n),p->level);
        s3k_audio_mix_ym_write(a,0,(uint8_t)(0x50+n),(uint8_t)((p->rate_scale<<6)|p->attack));
        s3k_audio_mix_ym_write(a,0,(uint8_t)(0x60+n),(uint8_t)((p->amplitude_modulation<<7)|p->decay));
        s3k_audio_mix_ym_write(a,0,(uint8_t)(0x70+n),p->sustain_rate);
        s3k_audio_mix_ym_write(a,0,(uint8_t)(0x80+n),(uint8_t)((p->sustain_level<<4)|p->release));
    }
    s3k_audio_mix_ym_write(a,0,0xb0,z->instrument.algorithm_feedback);
    s3k_audio_mix_ym_write(a,0,0xb4,0xc0);
    s3k_audio_mix_ym_write(a,0,0xa4,(uint8_t)((z->octave<<3)|(z->root>>8)));
    s3k_audio_mix_ym_write(a,0,0xa0,(uint8_t)z->root);
    s3k_audio_mix_ym_write(a,0,0x28,0xf0);
}
int main(int argc,char **argv) {
    assert(argc==3);FILE *in=fopen(argv[1],"rb");assert(in);
    unsigned count;assert(fread(&count,4,1,in)==1);assert(count<=4096);
    Zone *zones=calloc(count,sizeof *zones);assert(zones);
    assert(fread(zones,sizeof *zones,count,in)==count);fclose(in);
    unsigned limit=count<12?count:12;
    printf("zone,root,octave,algorithm,feedback\n");
    for(unsigned zi=0;zi<limit;zi++) {
        Zone *z=zones+zi;printf("%u,%u,%u,%u,%u\n",zi,z->root,z->octave,z->instrument.algorithm,z->instrument.feedback);
        for(unsigned mode=0;mode<3;mode++) {
            char name[512];snprintf(name,sizeof name,"%s-%u-%s.pcm",argv[2],zi,
                mode==0?"project":mode==1?"kit44100":"kit53267");
            FILE *out=fopen(name,"wb");assert(out);
            S3kAudioMix project;project_note(&project,z);
            ChaotixFm kit;ChaotixFmVoice voices[6]={0};
            voices[0].instrument=z->instrument;voices[0].octave=(uint8_t)z->octave;
            voices[0].frequency_number=(uint16_t)z->root;voices[0].keyed=true;
            voices[0].pan_ams_fms=0xc0;voices[0].retrigger=true;
            unsigned kit_rate=mode==2?53267:44100;
            chaotix_fm_begin(&kit,kit_rate);chaotix_fm_set_voices(&kit,voices);
            uint64_t acc=0;int32_t last=0,next=0;
            for(unsigned i=0;i<22050;i++) {
                int16_t pcm;
                if(!mode) {int16_t stereo[2];s3k_audio_mix_render(&project,stereo,1);pcm=stereo[0];}
                else {
                    acc+=kit_rate;
                    while(acc>=44100) {acc-=44100;int32_t pair[1][2]={{0,0}};
                        last=next;chaotix_fm_render(&kit,pair,1);next=pair[0][0];}
                    double value=last+(next-last)*(double)acc/44100;
                    value*=3.0/8;pcm=(int16_t)fmax(-32768,fmin(32767,value));
                }
                assert(fwrite(&pcm,2,1,out)==1);
            }
            fclose(out);
        }
    }
    free(zones);return 0;
}
