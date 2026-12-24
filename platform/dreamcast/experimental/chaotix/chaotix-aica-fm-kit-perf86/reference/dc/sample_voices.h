#ifndef CHAOTIX_DC_SAMPLE_VOICES_H
#define CHAOTIX_DC_SAMPLE_VOICES_H
#include "sample_bank.h"
#include "psg.h"

/* One native audio owner, six four-loop FM voices and four PSG voices. */
void chaotix_dc_sample_voices_begin(const ChaotixDcSampleBank *bank);
bool chaotix_dc_sample_voices_apply(const ChaotixSound *sound, const ChaotixPsg *psg,
                                    bool volume_only);
void chaotix_dc_sample_voices_advance(unsigned frames);
bool chaotix_dc_sample_voices_valid(void);
uint64_t chaotix_dc_sample_time(void);
void chaotix_dc_sample_voices_report(void);
#endif
