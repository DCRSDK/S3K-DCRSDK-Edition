#ifndef CHAOTIX_SOUND_H
#define CHAOTIX_SOUND_H

#include "pcm.h"

/* Decoded commands from the game's music data. Branches select native
 * command indices, never Z80 addresses or bytes in a console RAM image. */
typedef enum {
    CHAOTIX_MUSIC_NOTE,
    CHAOTIX_MUSIC_DURATION,
    CHAOTIX_MUSIC_FM_PAN,
    CHAOTIX_MUSIC_PORTAMENTO_SPEED,
    CHAOTIX_MUSIC_VOLUME,
    CHAOTIX_MUSIC_LEGATO,
    CHAOTIX_MUSIC_STACCATO,
    CHAOTIX_MUSIC_PSG_VOLUME,
    CHAOTIX_MUSIC_FM_INSTRUMENT,
    CHAOTIX_MUSIC_VIBRATO,
    CHAOTIX_MUSIC_STOP,
    CHAOTIX_MUSIC_PSG_NOISE,
    CHAOTIX_MUSIC_PSG_INSTRUMENT,
    CHAOTIX_MUSIC_JUMP,
    CHAOTIX_MUSIC_LOOP,
    CHAOTIX_MUSIC_CALL,
    CHAOTIX_MUSIC_RETURN,
    CHAOTIX_MUSIC_TEMPO_DIVIDER,
    CHAOTIX_MUSIC_TRANSPOSE,
    CHAOTIX_MUSIC_VIBRATO_MODE,
    CHAOTIX_MUSIC_COMMUNICATION,
    CHAOTIX_MUSIC_TEMPO,
} ChaotixMusicCommandType;

typedef struct {
    ChaotixMusicCommandType type;
    uint8_t parameters[4];
    bool has_duration;
    uint32_t next;
    uint32_t target;
} ChaotixMusicCommand;

typedef struct {
    uint32_t first_command;
    uint8_t transpose;
    uint8_t volume;
    uint8_t vibrato_envelope;
    uint8_t instrument;
} ChaotixMusicTrackData;

typedef struct {
    uint8_t detune;
    uint8_t multiple;
    uint8_t rate_scale;
    uint8_t attack;
    uint8_t decay;
    uint8_t sustain_rate;
    uint8_t sustain_level;
    uint8_t release;
    uint8_t level;
    bool amplitude_modulation;
    bool output;
} ChaotixFmOperator;

typedef struct {
    ChaotixFmOperator operators[4];
    /* Preserve the source byte too; some effects set its unused high bits. */
    uint8_t algorithm_feedback;
    uint8_t algorithm;
    uint8_t feedback;
} ChaotixFmInstrument;

typedef struct {
    uint8_t *values;
    size_t count;
} ChaotixVolumeEnvelope;

typedef struct {
    ChaotixMusicCommand *commands;
    size_t command_count;
    ChaotixFmInstrument *instruments;
    size_t instrument_count;
} ChaotixSoundData;

typedef struct {
    ChaotixSoundData data;
    ChaotixMusicTrackData tracks[13];
    uint8_t tempo_divider;
    uint8_t tempo;
} ChaotixMusicSong;

typedef struct {
    ChaotixMusicTrackData track;
    uint8_t channel;
} ChaotixSoundEffectTrack;

typedef struct {
    ChaotixSoundData data;
    ChaotixSoundEffectTrack tracks[5];
    unsigned track_count;
    uint8_t tempo_divider;
} ChaotixSoundEffect;

typedef struct {
    ChaotixMusicSong introduction;
    ChaotixMusicSong title;
    ChaotixMusicSong save_selection;
    ChaotixMusicSong practice;
    ChaotixMusicSong partner_release;
    ChaotixMusicSong metal_encounter;
    ChaotixMusicSong practice_tutorial;
    ChaotixMusicSong tutorial_return;
    ChaotixMusicSong techno_tower;
    ChaotixMusicSong speed_slider;
    ChaotixMusicSong marina_madness;
    ChaotixMusicSong botanic_base;
    ChaotixMusicSong stage_music_24;
    ChaotixMusicSong speed_boss;
    ChaotixMusicSong boss_encounter;
    ChaotixMusicSong marina_boss;
    ChaotixMusicSong techno_boss;
    ChaotixMusicSong arena_boss;
    ChaotixMusicSong botanic_boss;
    ChaotixMusicSong world_boss;
    ChaotixSoundEffect rumble;
    /* Music23 selects envelope72, whose original pointer reaches frequency
     * data. Its six reachable loop flags read immutable low-page bytes. */
    uint8_t encounter_noise_values[256];
    uint8_t encounter_noise_loop_targets[6];
    ChaotixSoundEffect checkpoint;
    ChaotixSoundEffect error;
    ChaotixSoundEffect menu_move;
    ChaotixSoundEffect jump;
    ChaotixSoundEffect ring_left;
    ChaotixSoundEffect ring_right;
    ChaotixSoundEffect skid;
    ChaotixSoundEffect climb;
    ChaotixSoundEffect metal_dash;
    ChaotixSoundEffect capsule_shake;
    ChaotixSoundEffect capsule_collapse;
    ChaotixSoundEffect capsule_open;
    ChaotixSoundEffect monitor_break;
    ChaotixSoundEffect grow;
    ChaotixSoundEffect shrink;
    /* The practice noise track indexes one note beyond the 84 PSG entries,
     * into the adjacent FM table. Own the complete contiguous source data. */
    uint16_t psg_frequencies[96];
    uint16_t fm_frequencies[12];
    ChaotixVolumeEnvelope volume_envelopes[14];
    uint8_t effect_priorities[128 - 0x2a];
    ChaotixSoundEffect partner_throw;
    ChaotixSoundEffect platform_break;
    ChaotixSoundEffect spring;
    ChaotixMusicSong mechanical_dance;
    ChaotixMusicSong from_party_to_party;
    ChaotixSoundEffect bonus_ring;
    ChaotixSoundEffect special_ring;
    ChaotixSoundEffect signpost;
    ChaotixSoundEffect warp;
    ChaotixMusicSong tube_panic;
    ChaotixSoundEffect barrier_bounce;
    ChaotixSoundEffect hurt;
    ChaotixSoundEffect special_sphere;
    ChaotixSoundEffect special_failure;
    ChaotixSoundEffect special_fall;
    ChaotixSoundEffect special_success;
    ChaotixMusicSong take_off;
    ChaotixMusicSong walkin;
    ChaotixMusicSong hyper_hyper;
    ChaotixMusicSong evening_star;
    ChaotixMusicSong moonrise;
    ChaotixMusicSong nice_meeting_you;
    ChaotixSoundEffect catcher_move;
    ChaotixSoundEffect catcher_start;
    ChaotixSoundEffect switch_click;
    ChaotixSoundEffect capsule_expand;
    ChaotixSoundEffect stand_swap;
    ChaotixSoundEffect catcher_stop;
    ChaotixMusicSong stage_clear;
    ChaotixMusicSong stage_tally;
    ChaotixMusicSong invincibility;
    ChaotixSoundEffect shield;
    ChaotixSoundEffect tally_complete;
    ChaotixSoundEffect boss_hit;
    ChaotixSoundEffect bomb_drop;
    ChaotixSoundEffect bomb;
    ChaotixSoundEffect wall_smash;
    ChaotixSoundEffect travel_platform;
    ChaotixSoundEffect bell;
    ChaotixSoundEffect marina_switch_move;
    ChaotixSoundEffect electric;
    ChaotixSoundEffect arena_arrival;
    ChaotixSoundEffect world_boss_attack;
    ChaotixSoundEffect world_piston_move;
    ChaotixSoundEffect arena_blink;
    ChaotixSoundEffect transport_move;
    ChaotixSoundEffect transport_loop;
    ChaotixSoundEffect transport_stop;
    ChaotixMusicSong arena_dark;
    ChaotixMusicSong arena_bright;
    ChaotixSoundEffect arena_clock;
    ChaotixSoundEffect arena_marker;
    ChaotixSoundEffect enemy_break;
    ChaotixSoundEffect launcher_compress;
    ChaotixSoundEffect launcher_launch;
    ChaotixMusicSong roulette;
    ChaotixMusicSong roulette_result;
    ChaotixSoundEffect roulette_tick;
    ChaotixSoundEffect cart_move;
    ChaotixSoundEffect spindash;
    ChaotixSoundEffect teleport;
    ChaotixMusicSong tachy_touch;
    ChaotixMusicSong tribute;
    ChaotixMusicSong destructive_power;
    ChaotixMusicSong just_another_day;
    ChaotixMusicSong decision;
    ChaotixSoundEffect effect_3e;
    ChaotixSoundEffect effect_44;
    ChaotixSoundEffect effect_4c;
    ChaotixSoundEffect effect_4e;
    ChaotixSoundEffect effect_4f;
    ChaotixSoundEffect effect_57;
    ChaotixSoundEffect effect_5d;
    ChaotixSoundEffect effect_6b;

} ChaotixSoundArt;

typedef struct {
    uint32_t command;
    uint8_t channel_type;
    uint32_t return_commands[3];
    unsigned call_depth;
    uint8_t loops[4];
    uint8_t tempo_divider;
    uint8_t duration_timer;
    uint8_t duration;
    uint8_t transpose;
    uint8_t volume;
    uint8_t vibrato_envelope;
    uint8_t instrument;
    uint8_t pan_ams_fms;
    uint8_t note;
    uint16_t frequency;
    uint16_t vibrato_value;
    uint8_t vibrato_parameters[4];
    uint8_t vibrato_wait;
    uint8_t vibrato_speed;
    uint8_t vibrato_delta;
    uint8_t vibrato_steps;
    uint8_t portamento_speed;
    uint8_t staccato;
    uint8_t staccato_timer;
    uint8_t volume_cursor;
    uint8_t noise_mode;
    uint8_t algorithm_feedback;
    bool playing;
    bool overridden;
    bool legato;
    bool volume_ended;
    bool vibrato_ended;
    bool noise_enabled;
} ChaotixSoundTrack;

typedef struct {
    ChaotixFmInstrument instrument;
    uint16_t frequency_number;
    uint8_t octave;
    uint8_t pan_ams_fms;
    bool keyed;
    bool retrigger;
} ChaotixFmVoice;

typedef struct {
    /* The driver retains the complete 16-bit pitch through PSG output.
     * Vibrato can underflow; the resulting upper write then selects a latch. */
    uint16_t divider;
    uint8_t attenuation;
    bool frequency_changed;
    bool volume_changed;
} ChaotixPsgVoice;

typedef enum {
    CHAOTIX_SOUND_RUNNING = 0,
    CHAOTIX_SOUND_PAUSE_REQUESTED = 1,
    CHAOTIX_SOUND_PAUSED = 2,
    CHAOTIX_SOUND_RESUME_REQUESTED = 128,
} ChaotixSoundPause;

typedef struct {
    bool play;
    uint8_t sample;
    uint8_t left_level;
    uint8_t right_level;
} ChaotixSoundSampleRequest;

typedef struct {
    const ChaotixMusicSong *song;
    ChaotixSoundTrack music[13];
    ChaotixSoundTrack fm_effects[3];
    ChaotixSoundTrack psg_effects[2];
    const ChaotixSoundEffect *effects[5];
    uint8_t fade_timer;
    uint8_t fade_delay;
    uint8_t fade_delay_timer;
    uint8_t fm_fade_volume;
    uint8_t tempo_counter;
    uint8_t tempo;
    ChaotixFmVoice fm[6];
    ChaotixPsgVoice psg[3];
    uint8_t noise_mode;
    uint8_t noise_attenuation;
    bool noise_mode_changed;
    bool noise_volume_changed;
    uint8_t requests[3];
    uint8_t queued_request;
    uint8_t current_priority;
    uint8_t update_counter;
    uint8_t update_rate;
    ChaotixSoundPause pause;
    ChaotixSoundSampleRequest pending_samples[4];
    uint8_t sample_send_count;
    uint8_t communication;
    bool force_mono;
} ChaotixSound;

/* SendPwmSamples announces pending channel values independently of playback.
 * UpdatePwm takes and clears them only when that wrapping send byte is nonzero.
 * Sega's transfer also discards idle values after its unconditional read. */
void chaotix_sound_send_samples(ChaotixSound *sound);
bool chaotix_sound_take_samples(ChaotixSound *sound, ChaotixSoundSampleRequest requests[4]);
void chaotix_sound_discard_samples(ChaotixSound *sound);

/* Owns decoded songs, sound effects, instruments and envelopes. The original ROM can
 * be freed after loading. Waveform synthesis is not implemented here. */
bool chaotix_sound_art_load(ChaotixSoundArt *art, const uint8_t *rom, size_t size);
void chaotix_sound_art_destroy(ChaotixSoundArt *art);
void chaotix_sound_begin(ChaotixSound *sound);
void chaotix_sound_start_music(ChaotixSound *sound, const ChaotixMusicSong *song);

/* PlaySound at 8F6E76 and the original driver's ProcessSoundQueue.
 * Producers enqueue in execution order. Selection runs before UpdateSound,
 * including while sound is paused; equal-priority effects replace selection. */
void chaotix_sound_queue(ChaotixSound *sound, uint8_t request);
/* PlayStageMusic8F6EC0 and PlayMusic8F6E72. The current-song byte belongs
 * to the session. Every request is sent, even when it repeats the current
 * song or the driver is paused. Attractions0..6 ignore level/time; all higher
 * attraction words take the original World Entrance branch. Levels above6
 * in that branch are unsupported and leave both owners unchanged. */
bool chaotix_sound_play_stage_music(ChaotixSound *sound,
                                    uint8_t *current_song,
                                    uint16_t attraction,
                                    uint16_t level,
                                    uint16_t raw_time_of_day);

void chaotix_sound_select_request(ChaotixSound *sound, const ChaotixSoundArt *art);

/* The sound interrupt visits this twice per VBlank. Carry starts one driver
 * update. Game effects can change update_rate; music requests restore 128. */
bool chaotix_sound_interrupt_phase(ChaotixSound *sound);
void chaotix_sound_request_pause(ChaotixSound *sound, bool paused);

/* Original UpdateSound order: handle pause, advance tempo and fade, consume
 * the queued request, update effects, then update music. Output is native voice parameters and
 * actual sample requests; these functions do not synthesize waveforms. */
void chaotix_sound_advance_tempo(ChaotixSound *sound);
bool chaotix_sound_update_fade(ChaotixSound *sound);
void chaotix_sound_pause(ChaotixSound *sound, bool paused);
bool chaotix_sound_request(ChaotixSound *sound, const ChaotixSoundArt *art, unsigned request);
bool chaotix_sound_update_effects(ChaotixSound *sound, const ChaotixSoundArt *art);
bool chaotix_sound_update_music(ChaotixSound *sound,
                                const ChaotixSoundArt *art,
                                ChaotixSoundSampleRequest requests[4]);

/* Full UpdateSound, after priority selection. Pause handling precedes tempo,
 * fade and request consumption. No sound request is supplied out of band. */
bool chaotix_sound_update(ChaotixSound *sound,
                          const ChaotixSoundArt *art,
                          ChaotixSoundSampleRequest requests[4]);

#endif
