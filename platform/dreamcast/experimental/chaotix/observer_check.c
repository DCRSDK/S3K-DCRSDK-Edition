#include "sonic_observer.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
uint64_t s3k_smps_clock(const S3kSmps *d) { return d->clock; }
static unsigned events,starts,stops;
static uint64_t previous;
static void publication(void *user,uint64_t clock,const ChaotixSound *s,
                        const ChaotixPsg *p,unsigned flags) {
    (void)user;(void)p;(void)flags;
    assert(clock>=previous);previous=clock;events++;
    starts+=s->fm[0].retrigger;stops+=!s->fm[0].keyed;
}
int main(void) {
    S3kSmps d={0};S3kSampleObserver o;
    s3k_sample_observer_begin(&o,&d,NULL,publication,NULL);
    S3kSoundOut out=s3k_sample_observer_output(&o);
    out.ym_write(out.user,0,0xb0,7);
    out.ym_write(out.user,0,0xb4,0xc0);
    for(unsigned i=0;i<4;i++) {
        out.ym_write(out.user,0,(uint8_t)(0x30+4*i),(uint8_t)(i+1));
        out.ym_write(out.user,0,(uint8_t)(0x40+4*i),(uint8_t)(20+i));
    }
    out.ym_write(out.user,0,0xa4,0x22);out.ym_write(out.user,0,0xa0,0x80);
    out.ym_write(out.user,0,0x28,0xf0);
    assert(starts==1 && o.sound.fm[0].keyed);
    assert(o.sound.fm[0].instrument.operators[1].multiple==3);
    assert(o.sound.fm[0].instrument.operators[2].multiple==2);
    unsigned before=events;
    out.ym_write(out.user,0,0x28,0xf0);assert(events==before && starts==1);
    out.ym_write(out.user,0,0x28,0);out.ym_write(out.user,0,0x28,0xf0);
    assert(starts==2 && stops>=2); /* Both edges survive the SAME clock. */
    ChaotixFmInstrument patch;unsigned minimum,group;
    assert(s3k_sample_normalize(&o.sound.fm[0],&patch,&minimum,&group));
    assert(minimum==20 && group==0 && patch.operators[0].level==0);
    assert(patch.operators[1].level==2);
    out.ym_write(out.user,0,0x28,0x10);
    assert(o.unsupported&S3K_SAMPLE_PARTIAL_KEY);
    out.ym_write(out.user,0,0x90,8);s3k_sample_observer_flush(&o);
    assert(o.unsupported&S3K_SAMPLE_SSG);
    out.ym_write(out.user,0,0x27,0x40);s3k_sample_observer_flush(&o);
    assert(o.unsupported&S3K_SAMPLE_FM3);
    out.ym_write(out.user,0,0x22,8);out.ym_write(out.user,0,0xb4,0xc1);
    s3k_sample_observer_flush(&o);assert(o.unsupported&S3K_SAMPLE_LFO);
    out.ym_write(out.user,0,0x2b,128);out.ym_write(out.user,0,0x2a,123);
    s3k_sample_observer_flush(&o);assert(o.dac_writes==1 && (o.unsupported&S3K_SAMPLE_DAC));
    out.psg_write(out.user,0x85);out.psg_write(out.user,0x12);
    out.psg_write(out.user,0x92);out.psg_write(out.user,0xe7);
    s3k_sample_observer_flush(&o);
    assert(o.psg.tones[0].divider==0x125 && o.sound.psg[0].attenuation==2);
    assert(o.psg.noise_mode==7);
    for(unsigned i=0;i<4;i++) o.sound.fm[0].instrument.operators[i].level=127;
    assert(!s3k_sample_normalize(&o.sound.fm[0],&patch,&minimum,&group));
    puts("Sonic sampled adapter: same-cycle edges, logical operators, silent normalization, PSG and unsupported modes passed");
    return 0;
}
