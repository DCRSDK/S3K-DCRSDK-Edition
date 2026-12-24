#ifndef S3K_CHAOTIX_OBSERVER_H
#define S3K_CHAOTIX_OBSERVER_H
/* Sonic register adapter. The supplied kit remains untouched; these types are
 * its input ABI, not its native Chaotix sequence parser. */
#include "chaotix-aica-fm-kit-perf86/reference/src/sound.h"
#include "chaotix-aica-fm-kit-perf86/reference/src/psg.h"
#include "s3k_smps.h"

enum {
    S3K_SAMPLE_LFO=1, S3K_SAMPLE_SSG=2, S3K_SAMPLE_FM3=4,
    S3K_SAMPLE_PARTIAL_KEY=8, S3K_SAMPLE_DAC=16
};
typedef void (*S3kSamplePublication)(void *, uint64_t, const ChaotixSound *,
                                     const ChaotixPsg *, unsigned);
typedef struct {
    S3kSmps *driver;
    S3kSoundOut reference;
    S3kSamplePublication publish;
    void *user;
    ChaotixSound sound;
    ChaotixPsg psg;
    uint8_t registers[2][256], keys[6], psg_latch;
    uint16_t tones[3];
    uint8_t attenuation[4], noise;
    uint64_t pending_clock, publications, dac_writes, key_edges;
    unsigned unsupported, seen_unsupported;
    bool pending;
} S3kSampleObserver;

/* Forward every write to reference too, if supplied. Call flush after each
 * driver publication, even if its timestamp equals the preceding one. */
void s3k_sample_observer_begin(S3kSampleObserver *, S3kSmps *,
    const S3kSoundOut *, S3kSamplePublication, void *);
S3kSoundOut s3k_sample_observer_output(S3kSampleObserver *);
void s3k_sample_observer_flush(S3kSampleObserver *);
/* Returns false for silent/unkeyed voices. No imaginary inaudible patches. */
bool s3k_sample_normalize(const ChaotixFmVoice *, ChaotixFmInstrument *,
                          unsigned *minimum, unsigned *group);
#endif
