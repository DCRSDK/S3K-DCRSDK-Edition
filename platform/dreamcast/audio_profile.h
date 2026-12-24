/* Port-local sampled audio timings; callback is unset outside console profiling. */
#ifndef S3K_DC_AUDIO_PROFILE_H
#define S3K_DC_AUDIO_PROFILE_H
#include <stdint.h>
extern uint64_t (*s3k_audio_now)(void);
extern int s3k_audio_synthesis_enabled; /* Hybrid mode skips synthesis only while live effects are silent. */
extern uint64_t s3k_audio_ticks[3]; /* sampled DAC, sampled chips, all V-int handlers */
extern uint64_t s3k_audio_samples,s3k_audio_probes;
#endif
