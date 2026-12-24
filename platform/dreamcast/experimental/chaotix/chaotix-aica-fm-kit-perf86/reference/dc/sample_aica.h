#ifndef CHAOTIX_DC_SAMPLE_AICA_H
#define CHAOTIX_DC_SAMPLE_AICA_H
#include "sample_bank.h"

/* Concrete sample commands. Slots 0..23 are FM; 24..27 are PSG; 28..31 are PCM. The host
 * verification supplies these same functions to inspect the emitted events. */
void chaotix_dc_sample_start(unsigned slot, unsigned wave, unsigned frequency,
                             unsigned volume, unsigned pan, bool delayed, uint64_t time);
void chaotix_dc_sample_update(unsigned slot, unsigned frequency, unsigned volume,
                              unsigned pan, uint64_t time);
void chaotix_dc_sample_sync(unsigned first_slot, uint64_t time);
void chaotix_dc_sample_publish(uint64_t time);
void chaotix_dc_sample_aica_poll(void);
bool chaotix_dc_sample_aica_begin(void);
void chaotix_dc_sample_aica_start_clock(void);
void chaotix_dc_sample_aica_end(void);
void chaotix_dc_sample_aica_hold(bool hold);
bool chaotix_dc_sample_aica_held(void);
bool chaotix_dc_sample_aica_idle(void);
uint32_t chaotix_dc_sample_aica_clock(void);
void chaotix_dc_sample_aica_delay(uint32_t ticks);
void chaotix_dc_sample_aica_report(void);
bool chaotix_dc_sample_pcm_load(const ChaotixPcmBank *source);
bool chaotix_dc_sample_pcm_queue(unsigned voice, unsigned sample, unsigned left, unsigned right);
void chaotix_dc_sample_pcm_commit(uint64_t time);
void chaotix_dc_sample_aica_commit(uint64_t time);
#endif
