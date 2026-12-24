#include "aica.h"
#include "sample_aica.h"
#include "sample_voices.h"
#include <kos.h>
#include <dc/sound/sound.h>
#include <stdio.h>

static mutex_t lock = MUTEX_INITIALIZER;
static kthread_t *thread;
static bool running;
static bool initialized;
static bool loading;
static uint32_t load_clock;

static void *poll_commands(void *argument)
{
    (void)argument;
    for (;;) {
        mutex_lock(&lock);
        bool live = running;
        mutex_unlock(&lock);
        if (!live) {
            break;
        }
        chaotix_dc_sample_aica_poll();
        thd_pass();
    }
    return NULL;
}

bool chaotix_dc_aica_begin(const ChaotixPcmBank *bank)
{
    if (snd_init() != 0) {
        return false;
    }
    if (!chaotix_dc_sample_aica_begin() || !chaotix_dc_sample_pcm_load(bank)) {
        spu_disable();
        chaotix_dc_sample_aica_end();
        snd_shutdown();
        return false;
    }
    running = true;
    thread = thd_create(false, poll_commands, NULL);
    if (!thread) {
        running = false;
        spu_disable();
        chaotix_dc_sample_aica_end();
        snd_shutdown();
        return false;
    }
    initialized = true;
    return true;
}

void chaotix_dc_aica_begin_load(void)
{
    if (!initialized || loading) {
        return;
    }
    /* dcload may disable interrupts. Complete the owned-channel mute while
     * both CPUs can still run. Keep all native pending requests in order. */
    chaotix_dc_sample_aica_hold(true);
    while (!chaotix_dc_sample_aica_held()) {
        thd_pass();
    }
    load_clock = chaotix_dc_sample_aica_clock();
    loading = true;
}

bool chaotix_dc_aica_write(const int16_t (*samples)[2], unsigned count)
{
    (void)samples;
    (void)count;
    if (!initialized || !chaotix_dc_sample_voices_valid()) {
        return false;
    }
    if (loading) {
        chaotix_dc_sample_aica_delay(chaotix_dc_sample_aica_clock() - load_clock);
        loading = false;
        chaotix_dc_sample_aica_hold(false);
    }
    /* No PCM stream or CPU mixer feeds the device. Commit the native frame's
     * note/control timeline only after the complete refresh has been produced. */
    chaotix_dc_sample_aica_commit(chaotix_dc_sample_time());
    return true;
}

void chaotix_dc_aica_report(void)
{
    printf("DC AICA37: resident FM/PSG/PCM commands; no software PCM stream\n");
    chaotix_dc_sample_aica_report();
}

void chaotix_dc_aica_end(void)
{
    if (!initialized) {
        return;
    }
    mutex_lock(&lock);
    running = false;
    mutex_unlock(&lock);
    thd_join(thread, NULL);
    spu_disable();
    chaotix_dc_sample_aica_end();
    snd_shutdown();
    initialized = false;
}
