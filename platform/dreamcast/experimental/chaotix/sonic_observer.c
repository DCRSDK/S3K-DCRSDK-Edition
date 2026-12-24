#include "sonic_observer.h"
#include <string.h>

static void snapshot(S3kSampleObserver *o) {
    static const unsigned carrier[8]={8,8,8,8,10,14,14,15};
    static const unsigned slot[4]={0,2,1,3};
    /* AICA square is unipolar PCM8: a 4096 peak-to-peak level gives the
     * reference Sonic PSG's +/-2048 swing before the final mixer gain.
     * Do not use the kit's 32512 full-scale divisor as an input level. */
    static const unsigned psg_level[16]={4096,3254,2584,2053,1631,1295,1029,817,
                                        649,516,410,325,258,205,163,0};
    unsigned flags=0;
    if(o->registers[0][0x27]&0xc0) flags|=S3K_SAMPLE_FM3;
    if(o->registers[0][0x2b]&0x80) flags|=S3K_SAMPLE_DAC;
    for(unsigned ch=0;ch<6;ch++) {
        unsigned part=ch/3, c=ch%3;
        const uint8_t *r=o->registers[part];
        ChaotixFmVoice *v=&o->sound.fm[ch];
        memset(&v->instrument,0,sizeof v->instrument);
        v->instrument.algorithm_feedback=r[0xb0+c];
        v->instrument.algorithm=r[0xb0+c]&7;
        v->instrument.feedback=(r[0xb0+c]>>3)&7;
        v->frequency_number=(uint16_t)(r[0xa0+c]|((r[0xa4+c]&7)<<8));
        v->octave=(r[0xa4+c]>>3)&7;
        v->pan_ams_fms=r[0xb4+c];
        v->keyed=o->keys[ch]!=0 && !(ch==5 && (flags&S3K_SAMPLE_DAC));
        if(v->keyed && o->keys[ch]!=15) flags|=S3K_SAMPLE_PARTIAL_KEY;
        if(v->keyed && (o->registers[0][0x22]&8) && (v->pan_ams_fms&0x37))
            flags|=S3K_SAMPLE_LFO;
        for(unsigned op=0;op<4;op++) {
            unsigned n=c+4*slot[op];
            ChaotixFmOperator *p=&v->instrument.operators[op];
            p->detune=(r[0x30+n]>>4)&7;p->multiple=r[0x30+n]&15;
            p->level=r[0x40+n]&127;p->rate_scale=r[0x50+n]>>6;
            p->attack=r[0x50+n]&31;p->decay=r[0x60+n]&31;
            p->amplitude_modulation=(r[0x60+n]&128)!=0;
            p->sustain_rate=r[0x70+n]&31;p->sustain_level=r[0x80+n]>>4;
            p->release=r[0x80+n]&15;
            p->output=(carrier[v->instrument.algorithm]&(1u<<op))!=0;
            if(v->keyed && (r[0x90+n]&8)) flags|=S3K_SAMPLE_SSG;
        }
    }
    for(unsigned i=0;i<3;i++) {
        o->sound.psg[i].divider=o->tones[i];
        o->sound.psg[i].attenuation=o->attenuation[i];
        o->psg.tones[i].divider=o->tones[i];
        o->psg.tones[i].level=psg_level[o->attenuation[i]];
    }
    o->sound.noise_mode=o->noise;o->sound.noise_attenuation=o->attenuation[3];
    o->psg.noise_mode=o->noise;
    o->psg.noise.level=psg_level[o->attenuation[3]];
    o->unsupported=flags;o->seen_unsupported|=flags;
}
void s3k_sample_observer_flush(S3kSampleObserver *o) {
    if(!o->pending) return;
    snapshot(o);o->publications++;
    if(o->publish) o->publish(o->user,o->pending_clock,&o->sound,&o->psg,o->unsupported);
    for(unsigned ch=0;ch<6;ch++) o->sound.fm[ch].retrigger=false;
    for(unsigned ch=0;ch<3;ch++) {
        o->sound.psg[ch].frequency_changed=false;o->sound.psg[ch].volume_changed=false;
    }
    o->sound.noise_mode_changed=false;o->sound.noise_volume_changed=false;
    o->pending=false;
}
static void pending(S3kSampleObserver *o) {
    uint64_t clock=o->driver?s3k_smps_clock(o->driver):0;
    if(o->pending && clock!=o->pending_clock) s3k_sample_observer_flush(o);
    o->pending_clock=clock;o->pending=true;
}
static void ym(void *user,unsigned part,uint8_t reg,uint8_t value) {
    S3kSampleObserver *o=user;
    if(o->reference.ym_write) o->reference.ym_write(o->reference.user,part,reg,value);
    if(part>1) return;
    if(!part && reg==0x2a) {o->dac_writes++;return;}
    /* Key transitions publish pending setup before changing the key mask.
     * Repeated masks do not retrigger operators which are already keyed. */
    if(!part && reg==0x28 && (value&3)<3) {
        unsigned ch=(value&3)+((value&4)?3:0),mask=value>>4;
        if(mask!=o->keys[ch]) {
            s3k_sample_observer_flush(o);pending(o);
            o->sound.fm[ch].retrigger=(mask&~o->keys[ch])!=0;
            o->keys[ch]=(uint8_t)mask;o->key_edges++;
            s3k_sample_observer_flush(o);
        }
        return;
    }
    pending(o);o->registers[part][reg]=value;
}
static uint8_t status(void *user) {
    S3kSampleObserver *o=user;
    return o->reference.ym_status?o->reference.ym_status(o->reference.user):0;
}
static void psg(void *user,uint8_t value) {
    S3kSampleObserver *o=user;
    if(o->reference.psg_write) o->reference.psg_write(o->reference.user,value);
    pending(o);
    if(value&128) o->psg_latch=(value>>4)&7;
    unsigned ch=o->psg_latch>>1;
    if(o->psg_latch&1) {
        o->attenuation[ch]=value&15;
        if(ch<3) o->sound.psg[ch].volume_changed=true;
        else o->sound.noise_volume_changed=true;
    } else if(ch==3) {
        o->noise=value&7;o->sound.noise_mode_changed=true;
    } else {
        if(value&128) o->tones[ch]=(o->tones[ch]&0x3f0)|(value&15);
        else o->tones[ch]=(o->tones[ch]&15)|((value&63)<<4);
        o->sound.psg[ch].frequency_changed=true;
    }
}
void s3k_sample_observer_begin(S3kSampleObserver *o,S3kSmps *driver,
    const S3kSoundOut *reference,S3kSamplePublication publish,void *user) {
    memset(o,0,sizeof *o);o->driver=driver;o->publish=publish;o->user=user;
    if(reference) o->reference=*reference;
    memset(o->attenuation,15,sizeof o->attenuation);
    for(unsigned part=0;part<2;part++) for(unsigned op=0;op<16;op++)
        o->registers[part][0x40+op]=127;
}
S3kSoundOut s3k_sample_observer_output(S3kSampleObserver *o) {
    S3kSoundOut out={ym,status,psg,o};return out;
}
bool s3k_sample_normalize(const ChaotixFmVoice *v,ChaotixFmInstrument *patch,
                         unsigned *minimum,unsigned *group) {
    if(!v->keyed) return false;
    *patch=v->instrument;*minimum=127;
    for(unsigned i=0;i<4;i++) if(patch->operators[i].output && patch->operators[i].level<*minimum)
        *minimum=patch->operators[i].level;
    if(*minimum==127) return false;
    for(unsigned i=0;i<4;i++) if(patch->operators[i].output)
        patch->operators[i].level-=(uint8_t)*minimum;
    *group=v->frequency_number<896?0:v->frequency_number<1024?1:v->frequency_number<1152?2:3;
    return true;
}
