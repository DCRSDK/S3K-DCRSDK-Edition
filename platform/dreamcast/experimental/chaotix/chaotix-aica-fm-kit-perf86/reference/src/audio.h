#ifndef CHAOTIX_AUDIO_H
#define CHAOTIX_AUDIO_H

#include "fm.h"
#include "psg.h"

#ifndef CHAOTIX_AUDIO_RATE
#ifdef __DREAMCAST__
#define CHAOTIX_AUDIO_RATE 22050
#else
#define CHAOTIX_AUDIO_RATE 48000
#endif
#endif

/* Capacity, not the length of every refresh: 22050 Hz needs 367/368. */
enum {
    CHAOTIX_AUDIO_FRAME_SAMPLES = (CHAOTIX_AUDIO_RATE + 59) / 60,
};

typedef struct {
    ChaotixSound sound;
    ChaotixFm fm;
    ChaotixPsg psg;
    ChaotixPcm pcm;
    uint64_t pcm_fraction;
    int16_t pcm_pair[2][2];
    unsigned pcm_position;
    unsigned frame_samples;
#ifdef __DREAMCAST__
    uint64_t synthesis_us;
    uint64_t fm_us;
    uint64_t psg_us;
    uint64_t pcm_us;
#endif
} ChaotixAudio;

unsigned chaotix_audio_samples_for_refresh(unsigned refresh);
void chaotix_audio_begin(ChaotixAudio *audio);
/* Publish the original mute/resume writes without advancing a driver tick or
 * rendering samples during synchronous native save I/O. */
void chaotix_audio_pause(ChaotixAudio *audio, bool paused);

/* Original sound interrupt: two rate-counter visits per VBlank, with queue
 * selection and a complete sound update on each carry. Render samples using
 * the independent continuous-output function below. Sample requests remain
 * pending until the scene explicitly transfers them. */
bool chaotix_audio_interrupt(ChaotixAudio *audio, const ChaotixSoundArt *art);
/* UpdatePwm transfers pending music-driver requests to the independent sample
 * mixer. It neither advances music nor renders audio. A later mixer visit
 * consumes the forwarded values; zero values cancel an unconsumed request. */
bool chaotix_audio_transfer_samples(ChaotixAudio *audio, const ChaotixPcmBank *bank);
/* The music interrupt and continuous sample output have independent timing. */
bool chaotix_audio_update(ChaotixAudio *audio, const ChaotixSoundArt *art, unsigned music_request);
void chaotix_audio_render(ChaotixAudio *audio, int16_t (*output)[2], size_t frames);

#endif
