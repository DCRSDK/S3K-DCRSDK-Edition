/* Standalone AICA FM/PSG audition with Sonic DAC percussion. */
#include <kos.h>
#include <dc/sound/sound.h>
#include <dc/spu.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "sonic_observer.h"
#include "sample_aica.h"
#include "sample_voices.h"
#include "audition_io.h"
#include "sonic_dac_stream.h"

KOS_INIT_FLAGS(INIT_DEFAULT);
static uint8_t rom[0x400000] __attribute__((aligned(32))),z80[8192];
static S3kMemory memory;
static S3kSmps driver;
static S3kSampleObserver observer;
static kthread_t *consumer;
static volatile bool running;
static bool valid=true;
static unsigned warned;
float s3k_audition_fm_gain=1;
const char *chaotix_dc_bank_path(void) {return "/cd/sonic-fm.bank";}
void chaotix_dc_report(const char *format,...) {
    va_list args;va_start(args,format);vprintf(format,args);va_end(args);
}
static void *poll_commands(void *argument) {
    (void)argument;
    while(running) {chaotix_dc_sample_aica_poll();thd_pass();}
    return NULL;
}
static void advance(uint64_t cycles) {
    uint64_t target=cycles*22050/S3K_SMPS_Z80_CLOCK;
    uint64_t now=chaotix_dc_sample_time();
    if(target>now) chaotix_dc_sample_voices_advance((unsigned)(target-now));
}
static void publication(void *unused,uint64_t cycles,const ChaotixSound *sound,
                        const ChaotixPsg *psg,unsigned flags) {
    (void)unused;
    advance(cycles);
    unsigned newly=flags&~warned;
    if(newly) {printf("Sonic sampled feature flags: %u (DAC streamed separately)\n",flags);warned|=flags;}
    if(flags&~S3K_SAMPLE_DAC) {valid=false;return;}
    if(!chaotix_dc_sample_voices_apply(sound,psg,false)) valid=false;
}
int main(int argc,char **argv) {
    (void)argc;(void)argv;
    vid_set_mode(DM_640x480,PM_RGB565);s3k_audition_console();
    s3k_audition_log("Sonic sampled-instrument AICA audition r8\nA: ring, B: jump, X: AIZ, Y: Data Select\nLeft/right: song; Up: percussion only\nDown: full mix; Start: exit. Reference level.\n");
    s3k_audition_stage("ROM read starting");
    if(!s3k_audition_read("/cd/Sonic3K.md",rom,sizeof rom)) {s3k_audition_log("ROM load failed\n");return 1;}
    s3k_audition_stage("ROM bulk read complete");
    if(s3k_rom_open(&memory.rom,rom,sizeof rom)!=S3K_OK) {s3k_audition_log("ROM validation failed\n");return 1;}
    s3k_audition_stage("sound firmware initialization");
    if(snd_init()!=0) {s3k_audition_log("Sound initialization failed\n");return 1;}
    s3k_audition_stage("sound firmware ready; bank initialization");
    if(!chaotix_dc_sample_aica_begin()) {s3k_audition_log("ERROR: bank/AICA initialization failed\n");spu_disable();snd_shutdown();return 1;}
    if(!sonic_dac_stream_begin(&driver)) {
        s3k_audition_log("DAC stream initialization failed\n");
        spu_disable();chaotix_dc_sample_aica_end();snd_shutdown();return 1;
    }
    s3k_audition_stage("bank/AICA transport ready");
    running=true;consumer=thd_create(false,poll_commands,NULL);
    if(!consumer) {sonic_dac_stream_end();spu_disable();chaotix_dc_sample_aica_end();snd_shutdown();return 1;}
    S3kSoundOut dac_out=sonic_dac_output(&sonic_dac);
    s3k_sample_observer_begin(&observer,&driver,&dac_out,publication,NULL);
    S3kSoundOut out=s3k_sample_observer_output(&observer);
    if(s3k_smps_init(&driver,&memory,z80,&out)!=S3K_OK) valid=false;
    s3k_audition_stage("Sonic SMPS initialized");
    driver.model_stall=1;
    unsigned previous=0,selected=1;
    s3k_audition_log("READY: starting DAC stream and controls; ring first.\n");
    /* Print startup text before starting either timeline; framebuffer logging
       must not become a percussion-only startup delay. */
    if(!sonic_dac_stream_start()) {
        s3k_audition_log("ERROR: DAC worker startup failed\n");
        running=false;thd_join(consumer,NULL);sonic_dac_stream_end();
        spu_disable();chaotix_dc_sample_aica_end();snd_shutdown();return 1;
    }
    chaotix_dc_sample_aica_start_clock();
    uint64_t began=timer_us_gettime64(),fraction=0,cycle_fraction=0,total_busy=0;
    for(unsigned frame=0;valid;frame++) {
        uint64_t tick=timer_us_gettime64();
        maple_device_t *pad=maple_enum_type(0,MAPLE_FUNC_CONTROLLER);
        cont_state_t *state=pad?(cont_state_t *)maple_dev_status(pad):NULL;
        unsigned pressed=state?state->buttons&~previous:0;previous=state?state->buttons:0;
        if(pressed&CONT_START) break;
        if(frame==0 || (pressed&CONT_A)) z80[0x1c0b]=0x33;
        if(pressed&CONT_B) z80[0x1c0b]=0x62;
        if(pressed&CONT_X) z80[0x1c0a]=1;
        if(pressed&CONT_Y) z80[0x1c0a]=0x2f;
        if(pressed&(CONT_DPAD_RIGHT|CONT_DPAD_LEFT)) {selected=selected==1?0x2f:1;z80[0x1c0a]=(uint8_t)selected;}
        if(pressed&(CONT_DPAD_UP|CONT_DPAD_DOWN)) {
            s3k_audition_fm_gain=(pressed&CONT_DPAD_UP)?0:1;
            if(!chaotix_dc_sample_voices_apply(&observer.sound,&observer.psg,true))valid=false;
            s3k_audition_log("Listening: %s\n",s3k_audition_fm_gain?"full mix":"percussion only");
        }
        fraction+=SONIC_DAC_RATE;unsigned samples=(unsigned)(fraction/60);fraction%=60;
        for(unsigned i=0;i<samples;i++) {
            cycle_fraction+=S3K_SMPS_Z80_CLOCK;
            unsigned cycles=(unsigned)(cycle_fraction/SONIC_DAC_RATE),writes;
            cycle_fraction%=SONIC_DAC_RATE;
            if(s3k_smps_dac_cycles(&driver,cycles,&writes)!=S3K_OK){valid=false;break;}
            sonic_dac_sample(&sonic_dac);
        }
        if(!valid)break;
        s3k_sample_observer_flush(&observer);
        if(s3k_smps_vint(&driver)!=S3K_OK) break;
        s3k_sample_observer_flush(&observer);advance(s3k_smps_clock(&driver));
        chaotix_dc_sample_aica_commit(chaotix_dc_sample_time());
        total_busy+=timer_us_gettime64()-tick;
        if(frame%300==299) {
            printf("Sonic sampled: %llu us/frame producer; request %02x\n",(unsigned long long)(total_busy/300),selected);
            total_busy=0;chaotix_dc_sample_aica_report();sonic_dac_stream_report();
        }
        uint64_t deadline=began+((uint64_t)frame+1)*1000000/60;
        while(timer_us_gettime64()<deadline) thd_sleep(1);
    }
    printf("Audition ended: valid=%u, key_edges=%llu, DAC writes streamed=%llu\n",valid,
        (unsigned long long)observer.key_edges,(unsigned long long)observer.dac_writes);
    running=false;thd_join(consumer,NULL);sonic_dac_stream_report();sonic_dac_stream_end();spu_disable();
    chaotix_dc_sample_aica_end();snd_shutdown();return valid?0:1;
}
