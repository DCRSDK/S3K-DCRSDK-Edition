#include "sound.h"

#include <stdlib.h>
#include <string.h>

typedef struct {
    size_t rom_offset;
    ChaotixMusicCommand command;
} DecodedCommand;

typedef struct {
    DecodedCommand *commands;
    size_t count;
    size_t capacity;
    size_t bank_offset;
} MusicDecoder;

static unsigned little_word(const uint8_t *data)
{
    return data[0] | (unsigned)data[1] << 8;
}

static bool add_command(MusicDecoder *decoder, size_t offset, uint32_t *index)
{
    if (offset < decoder->bank_offset || offset >= decoder->bank_offset + 0x8000) {
        return false;
    }
    for (size_t existing = 0; existing < decoder->count; existing++) {
        if (decoder->commands[existing].rom_offset == offset) {
            *index = (uint32_t)existing;
            return true;
        }
    }
    if (decoder->count == decoder->capacity) {
        size_t capacity = decoder->capacity ? decoder->capacity * 2 : 128;
        DecodedCommand *commands = realloc(decoder->commands, capacity * sizeof(*commands));
        if (!commands) {
            return false;
        }
        decoder->commands = commands;
        decoder->capacity = capacity;
    }
    *index = (uint32_t)decoder->count;
    decoder->commands[decoder->count++] = (DecodedCommand){.rom_offset = offset};
    return true;
}

static bool decode_command(MusicDecoder *decoder, size_t index, const uint8_t *rom)
{
    size_t offset = decoder->commands[index].rom_offset;
    unsigned code = rom[offset];
    const uint8_t *parameters = rom + offset + 1;
    size_t length = 1;
    bool next = true;
    unsigned target = 0;
    ChaotixMusicCommand command = {.next = UINT32_MAX, .target = UINT32_MAX};
    if (code < 0x80) {
        command.type = CHAOTIX_MUSIC_DURATION;
        command.parameters[0] = (uint8_t)code;
    } else if (code < 0xe0) {
        command.type = CHAOTIX_MUSIC_NOTE;
        command.parameters[0] = (uint8_t)code;
        if (parameters[0] < 0x80) {
            command.has_duration = true;
            command.parameters[1] = parameters[0];
            length++;
        }
    } else {
        switch (code) {
        case 0xe0:
            command.type = CHAOTIX_MUSIC_FM_PAN;
            length = 2;
            break;
        case 0xe1:
            command.type = CHAOTIX_MUSIC_PORTAMENTO_SPEED;
            length = 2;
            break;
        case 0xe2:
            command.type = CHAOTIX_MUSIC_COMMUNICATION;
            length = 2;
            break;
        case 0xe6:
            command.type = CHAOTIX_MUSIC_VOLUME;
            length = 2;
            break;
        case 0xe7:
            command.type = CHAOTIX_MUSIC_LEGATO;
            break;
        case 0xe8:
            command.type = CHAOTIX_MUSIC_STACCATO;
            length = 2;
            break;
        case 0xec:
            command.type = CHAOTIX_MUSIC_PSG_VOLUME;
            length = 2;
            break;
        case 0xef:
            command.type = CHAOTIX_MUSIC_FM_INSTRUMENT;
            length = parameters[0] & 0x80 ? 3 : 2;
            break;
        case 0xf0:
            command.type = CHAOTIX_MUSIC_VIBRATO;
            length = 5;
            break;
        case 0xf2:
            command.type = CHAOTIX_MUSIC_STOP;
            next = false;
            break;
        case 0xf3:
            command.type = CHAOTIX_MUSIC_PSG_NOISE;
            length = 2;
            break;
        case 0xf4:
            command.type = CHAOTIX_MUSIC_VIBRATO_MODE;
            length = 2;
            break;
        case 0xf5:
            command.type = CHAOTIX_MUSIC_PSG_INSTRUMENT;
            length = 2;
            break;
        case 0xf6:
            command.type = CHAOTIX_MUSIC_JUMP;
            target = little_word(parameters);
            length = 3;
            next = false;
            break;
        case 0xf7:
            command.type = CHAOTIX_MUSIC_LOOP;
            target = little_word(parameters + 2);
            length = 5;
            break;
        case 0xf8:
            command.type = CHAOTIX_MUSIC_CALL;
            target = little_word(parameters);
            length = 3;
            break;
        case 0xf9:
            command.type = CHAOTIX_MUSIC_RETURN;
            next = false;
            break;
        case 0xfa:
            command.type = CHAOTIX_MUSIC_TEMPO_DIVIDER;
            length = 2;
            break;
        case 0xff:
            if (parameters[0] != 0) {
                return false;
            }
            command.type = CHAOTIX_MUSIC_TEMPO;
            length = 3;
            break;
        case 0xfb:
            command.type = CHAOTIX_MUSIC_TRANSPOSE;
            length = 2;
            break;
        default:
            return false;
        }
        memcpy(command.parameters, parameters, length - 1);
        if (command.type == CHAOTIX_MUSIC_JUMP || command.type == CHAOTIX_MUSIC_CALL) {
            memset(command.parameters, 0, sizeof(command.parameters));
        } else if (command.type == CHAOTIX_MUSIC_LOOP) {
            command.parameters[2] = 0;
            command.parameters[3] = 0;
        }
    }
    if (offset + length > decoder->bank_offset + 0x8000) {
        return false;
    }
    if (next && !add_command(decoder, offset + length, &command.next)) {
        return false;
    }
    if (target &&
        (target < 0x8000 ||
         !add_command(decoder, decoder->bank_offset + target - 0x8000, &command.target))) {
        return false;
    }
    decoder->commands[index].command = command;
    return true;
}

static bool load_sound_data(ChaotixSoundData *data,
                            MusicDecoder *decoder,
                            const uint8_t *rom,
                            size_t offset)
{
    for (size_t index = 0; index < decoder->count; index++) {
        if (!decode_command(decoder, index, rom)) {
            return false;
        }
    }
    data->commands = malloc(decoder->count * sizeof(*data->commands));
    if (!data->commands) {
        return false;
    }
    data->command_count = decoder->count;
    for (size_t index = 0; index < decoder->count; index++) {
        data->commands[index] = decoder->commands[index].command;
        const ChaotixMusicCommand *command = &data->commands[index];
        if (command->type == CHAOTIX_MUSIC_FM_INSTRUMENT) {
            unsigned instrument = command->parameters[0];
            if (instrument & 0x80) {
                return false;
            }
            if (data->instrument_count <= instrument) {
                data->instrument_count = instrument + 1;
            }
        }
    }
    unsigned source = little_word(rom + offset);
    if (source < 0x8000 || source + data->instrument_count * 25 > 0x10000) {
        return false;
    }
    if (data->instrument_count) {
        data->instruments = calloc(data->instrument_count, sizeof(*data->instruments));
    }
    if (data->instrument_count && !data->instruments) {
        return false;
    }
    for (size_t index = 0; index < data->instrument_count; index++) {
        const uint8_t *bytes = rom + decoder->bank_offset + source - 0x8000 + index * 25;
        ChaotixFmInstrument *instrument = &data->instruments[index];
        instrument->algorithm_feedback = bytes[0];
        instrument->algorithm = bytes[0] & 7;
        instrument->feedback = (bytes[0] >> 3) & 7;
        for (unsigned operator_index = 0; operator_index < 4; operator_index++) {
            instrument->operators[operator_index] = (ChaotixFmOperator){
                .detune = (bytes[1 + operator_index] >> 4) & 7,
                .multiple = bytes[1 + operator_index] & 15,
                .rate_scale = bytes[5 + operator_index] >> 6,
                .attack = bytes[5 + operator_index] & 31,
                .decay = bytes[9 + operator_index] & 31,
                .amplitude_modulation = (bytes[9 + operator_index] & 0x80) != 0,
                .sustain_rate = bytes[13 + operator_index] & 31,
                .sustain_level = bytes[17 + operator_index] >> 4,
                .release = bytes[17 + operator_index] & 15,
                .level = bytes[21 + operator_index] & 127,
                .output = (bytes[21 + operator_index] & 128) != 0,
            };
        }
    }
    return true;
}

static bool load_song(ChaotixMusicSong *song, const uint8_t *rom, size_t offset)
{
    /* These songs use six FM tracks, three PSG tracks and four PCM tracks.
     * Resolve each source bank's pointers only while decoding. */
    if (rom[offset + 2] != 6 || rom[offset + 3] != 3) {
        return false;
    }
    MusicDecoder decoder = {.bank_offset = offset & ~(size_t)0x7fff};
    song->tempo_divider = rom[offset + 4];
    song->tempo = rom[offset + 5];
    const uint8_t *metadata = rom + offset + 6;
    bool valid = false;
    for (unsigned index = 0; index < 13; index++) {
        unsigned source = little_word(metadata);
        ChaotixMusicTrackData *track = &song->tracks[index];
        if (source < 0x8000 ||
            !add_command(&decoder, decoder.bank_offset + source - 0x8000, &track->first_command)) {
            goto done;
        }
        track->transpose = metadata[2];
        track->volume = metadata[3];
        if (index >= 6 && index < 9) {
            track->vibrato_envelope = metadata[4];
            track->instrument = metadata[5];
            metadata += 6;
        } else {
            metadata += 4;
        }
    }
    valid = load_sound_data(&song->data, &decoder, rom, offset);

done:
    free(decoder.commands);
    return valid;
}

static bool load_effect(ChaotixSoundEffect *effect, const uint8_t *rom, size_t offset)
{
    const uint8_t *header = rom + offset;
    if (!header[3] || header[3] > 5) {
        return false;
    }
    effect->tempo_divider = header[2];
    effect->track_count = header[3];
    MusicDecoder decoder = {.bank_offset = offset & ~(size_t)0x7fff};
    bool valid = false;
    for (unsigned index = 0; index < effect->track_count; index++) {
        const uint8_t *metadata = header + 4 + index * 6;
        ChaotixSoundEffectTrack *entry = &effect->tracks[index];
        if (metadata[0] != 0x80) {
            goto done;
        }
        if (metadata[1] >= 4 && metadata[1] <= 6) {
            entry->channel = metadata[1] - 1;
        } else if (metadata[1] == 0xa0 || metadata[1] == 0xc0) {
            entry->channel = metadata[1] == 0xa0 ? 7 : 8;
        } else {
            goto done;
        }
        entry->track.transpose = metadata[4];
        entry->track.volume = metadata[5];
        unsigned source = little_word(metadata + 2);
        if (source < 0x8000 || !add_command(&decoder,
                                            decoder.bank_offset + source - 0x8000,
                                            &entry->track.first_command)) {
            goto done;
        }
    }
    valid = load_sound_data(&effect->data, &decoder, rom, offset);

done:
    free(decoder.commands);
    return valid;
}

void chaotix_sound_art_destroy(ChaotixSoundArt *art)
{
    free(art->decision.data.commands);
    free(art->decision.data.instruments);
    free(art->effect_3e.data.commands);
    free(art->effect_3e.data.instruments);
    free(art->effect_44.data.commands);
    free(art->effect_44.data.instruments);
    free(art->effect_4c.data.commands);
    free(art->effect_4c.data.instruments);
    free(art->effect_4e.data.commands);
    free(art->effect_4e.data.instruments);
    free(art->effect_4f.data.commands);
    free(art->effect_4f.data.instruments);
    free(art->effect_57.data.commands);
    free(art->effect_57.data.instruments);
    free(art->effect_5d.data.commands);
    free(art->effect_5d.data.instruments);
    free(art->effect_6b.data.commands);
    free(art->effect_6b.data.instruments);
    free(art->introduction.data.commands);
    free(art->title.data.commands);
    free(art->tribute.data.commands);
    free(art->tribute.data.instruments);
    free(art->destructive_power.data.commands);
    free(art->destructive_power.data.instruments);
    free(art->just_another_day.data.commands);
    free(art->just_another_day.data.instruments);
    free(art->take_off.data.commands);
    free(art->walkin.data.commands);
    free(art->hyper_hyper.data.commands);
    free(art->evening_star.data.commands);
    free(art->moonrise.data.commands);
    free(art->save_selection.data.commands);
    free(art->practice.data.commands);
    free(art->partner_release.data.commands);
    free(art->metal_encounter.data.commands);
    free(art->practice_tutorial.data.commands);
    free(art->tutorial_return.data.commands);
    free(art->techno_tower.data.commands);
    free(art->techno_tower.data.instruments);
    free(art->speed_slider.data.commands);
    free(art->speed_slider.data.instruments);
    free(art->marina_madness.data.commands);
    free(art->marina_madness.data.instruments);
    free(art->botanic_base.data.commands);
    free(art->botanic_base.data.instruments);
    free(art->stage_music_24.data.commands);
    free(art->stage_music_24.data.instruments);
    free(art->introduction.data.instruments);
    free(art->title.data.instruments);
    free(art->take_off.data.instruments);
    free(art->walkin.data.instruments);
    free(art->hyper_hyper.data.instruments);
    free(art->evening_star.data.instruments);
    free(art->moonrise.data.instruments);
    free(art->nice_meeting_you.data.commands);
    free(art->nice_meeting_you.data.instruments);
    free(art->catcher_move.data.commands);
    free(art->catcher_move.data.instruments);
    free(art->catcher_start.data.commands);
    free(art->catcher_start.data.instruments);
    free(art->switch_click.data.commands);
    free(art->switch_click.data.instruments);
    free(art->capsule_expand.data.commands);
    free(art->capsule_expand.data.instruments);
    free(art->stand_swap.data.commands);
    free(art->stand_swap.data.instruments);
    free(art->catcher_stop.data.commands);
    free(art->catcher_stop.data.instruments);
    free(art->invincibility.data.commands);
    free(art->invincibility.data.instruments);
    free(art->shield.data.commands);
    free(art->shield.data.instruments);
    free(art->stage_tally.data.commands);
    free(art->stage_tally.data.instruments);
    free(art->tally_complete.data.commands);
    free(art->tally_complete.data.instruments);
    free(art->stage_clear.data.commands);
    free(art->stage_clear.data.instruments);
    free(art->bomb.data.commands);
    free(art->bomb.data.instruments);
    free(art->wall_smash.data.commands);
    free(art->wall_smash.data.instruments);
    free(art->bomb_drop.data.commands);
    free(art->bomb_drop.data.instruments);
    free(art->boss_hit.data.commands);
    free(art->boss_hit.data.instruments);
    free(art->travel_platform.data.commands);
    free(art->travel_platform.data.instruments);
    free(art->bell.data.commands);
    free(art->bell.data.instruments);
    free(art->marina_switch_move.data.commands);
    free(art->marina_switch_move.data.instruments);
    free(art->electric.data.commands);
    free(art->electric.data.instruments);
    free(art->transport_move.data.commands);
    free(art->transport_move.data.instruments);
    free(art->transport_loop.data.commands);
    free(art->transport_loop.data.instruments);
    free(art->transport_stop.data.commands);
    free(art->transport_stop.data.instruments);
    free(art->arena_bright.data.commands);
    free(art->arena_bright.data.instruments);
    free(art->launcher_compress.data.commands);
    free(art->launcher_compress.data.instruments);
    free(art->launcher_launch.data.commands);
    free(art->launcher_launch.data.instruments);
    free(art->enemy_break.data.commands);
    free(art->enemy_break.data.instruments);
    free(art->arena_marker.data.commands);
    free(art->arena_marker.data.instruments);
    free(art->arena_clock.data.commands);
    free(art->arena_clock.data.instruments);
    free(art->arena_dark.data.commands);
    free(art->arena_dark.data.instruments);
    free(art->roulette.data.commands);
    free(art->roulette.data.instruments);
    free(art->roulette_result.data.commands);
    free(art->roulette_result.data.instruments);
    free(art->roulette_tick.data.commands);
    free(art->roulette_tick.data.instruments);
    free(art->cart_move.data.commands);
    free(art->cart_move.data.instruments);
    free(art->tachy_touch.data.commands);
    free(art->tachy_touch.data.instruments);
    free(art->spindash.data.commands);
    free(art->spindash.data.instruments);
    free(art->teleport.data.commands);
    free(art->teleport.data.instruments);
    free(art->save_selection.data.instruments);
    free(art->practice.data.instruments);
    free(art->partner_release.data.instruments);
    free(art->metal_encounter.data.instruments);
    free(art->practice_tutorial.data.instruments);
    free(art->tutorial_return.data.instruments);
    free(art->checkpoint.data.commands);
    free(art->checkpoint.data.instruments);
    free(art->error.data.commands);
    free(art->error.data.instruments);
    free(art->menu_move.data.commands);
    free(art->menu_move.data.instruments);
    free(art->jump.data.commands);
    free(art->jump.data.instruments);
    free(art->ring_left.data.commands);
    free(art->ring_left.data.instruments);
    free(art->ring_right.data.commands);
    free(art->ring_right.data.instruments);
    free(art->skid.data.commands);
    free(art->skid.data.instruments);
    free(art->partner_throw.data.commands);
    free(art->partner_throw.data.instruments);
    free(art->platform_break.data.commands);
    free(art->platform_break.data.instruments);
    free(art->spring.data.commands);
    free(art->spring.data.instruments);
    free(art->speed_boss.data.commands);
    free(art->speed_boss.data.instruments);
    free(art->boss_encounter.data.commands);
    free(art->boss_encounter.data.instruments);
    free(art->marina_boss.data.commands);
    free(art->marina_boss.data.instruments);
    free(art->arena_boss.data.commands);
    free(art->arena_boss.data.instruments);
    free(art->botanic_boss.data.commands);
    free(art->botanic_boss.data.instruments);
    free(art->world_boss.data.commands);
    free(art->world_boss.data.instruments);
    free(art->world_piston_move.data.commands);
    free(art->world_piston_move.data.instruments);
    free(art->world_boss_attack.data.commands);
    free(art->world_boss_attack.data.instruments);
    free(art->arena_arrival.data.commands);
    free(art->arena_arrival.data.instruments);
    free(art->arena_blink.data.commands);
    free(art->arena_blink.data.instruments);
    free(art->techno_boss.data.commands);
    free(art->techno_boss.data.instruments);
    free(art->rumble.data.commands);
    free(art->rumble.data.instruments);
    free(art->mechanical_dance.data.commands);
    free(art->mechanical_dance.data.instruments);
    free(art->from_party_to_party.data.commands);
    free(art->from_party_to_party.data.instruments);
    free(art->bonus_ring.data.commands);
    free(art->bonus_ring.data.instruments);
    free(art->special_ring.data.commands);
    free(art->special_ring.data.instruments);
    free(art->signpost.data.commands);
    free(art->signpost.data.instruments);
    free(art->warp.data.commands);
    free(art->warp.data.instruments);
    free(art->tube_panic.data.commands);
    free(art->tube_panic.data.instruments);
    free(art->barrier_bounce.data.commands);
    free(art->barrier_bounce.data.instruments);
    free(art->hurt.data.commands);
    free(art->hurt.data.instruments);
    free(art->special_sphere.data.commands);
    free(art->special_sphere.data.instruments);
    free(art->special_failure.data.commands);
    free(art->special_failure.data.instruments);
    free(art->special_fall.data.commands);
    free(art->special_fall.data.instruments);
    free(art->special_success.data.commands);
    free(art->special_success.data.instruments);
    free(art->climb.data.commands);
    free(art->climb.data.instruments);
    free(art->metal_dash.data.commands);
    free(art->metal_dash.data.instruments);
    free(art->capsule_shake.data.commands);
    free(art->capsule_shake.data.instruments);
    free(art->capsule_collapse.data.commands);
    free(art->capsule_collapse.data.instruments);
    free(art->capsule_open.data.commands);
    free(art->capsule_open.data.instruments);
    free(art->monitor_break.data.commands);
    free(art->monitor_break.data.instruments);
    free(art->grow.data.commands);
    free(art->grow.data.instruments);
    free(art->shrink.data.commands);
    free(art->shrink.data.instruments);
    for (unsigned index = 0; index < 14; index++) {
        free(art->volume_envelopes[index].values);
    }
    *art = (ChaotixSoundArt){0};
}

bool chaotix_sound_art_load(ChaotixSoundArt *art, const uint8_t *rom, size_t size)
{
    if (!art || !rom || size != 0x300000) {
        return false;
    }
    ChaotixSoundArt loaded = {0};
    if (!load_song(&loaded.decision, rom, 0x4d67a) ||
        !load_effect(&loaded.effect_3e, rom, 0x564f8) ||
        !load_effect(&loaded.effect_44, rom, 0x5668b) ||
        !load_effect(&loaded.effect_4c, rom, 0x56880) ||
        !load_effect(&loaded.effect_4e, rom, 0x568f0) ||
        !load_effect(&loaded.effect_4f, rom, 0x56926) ||
        !load_effect(&loaded.effect_57, rom, 0x56ad0) ||
        !load_effect(&loaded.effect_5d, rom, 0x56c44) ||
        !load_effect(&loaded.effect_6b, rom, 0x56f11) ||
        !load_song(&loaded.techno_tower, rom, 0x40d61) ||
        !load_song(&loaded.speed_slider, rom, 0x41904) ||
        !load_song(&loaded.marina_madness, rom, 0x428a6) ||
        !load_song(&loaded.botanic_base, rom, 0x4349a) ||
        !load_song(&loaded.stage_music_24, rom, 0x4dc41) ||
        !load_song(&loaded.speed_boss, rom, 0x4a58c) ||
        !load_song(&loaded.boss_encounter, rom, 0x4d9f4) ||
        !load_song(&loaded.marina_boss, rom, 0x4ac3c) ||
        !load_song(&loaded.techno_boss, rom, 0x49fb0) ||
        !load_song(&loaded.arena_boss, rom, 0x4b6f5) ||
        !load_song(&loaded.botanic_boss, rom, 0x4b082) ||
        !load_song(&loaded.world_boss, rom, 0x4c8fa) ||
        !load_effect(&loaded.world_boss_attack, rom, 0x56bb0) ||
        !load_effect(&loaded.world_piston_move, rom, 0x56a6d) ||
        !load_effect(&loaded.rumble, rom, 0x56201) ||
        !load_song(&loaded.introduction, rom, 0x474e3) || !load_song(&loaded.title, rom, 0x477f0) ||
        !load_song(&loaded.take_off, rom, 0x48000) || !load_song(&loaded.walkin, rom, 0x45dee) ||
        !load_song(&loaded.hyper_hyper, rom, 0x461be) ||
        !load_song(&loaded.evening_star, rom, 0x468e5) ||
        !load_song(&loaded.moonrise, rom, 0x46fe8) ||
        !load_song(&loaded.nice_meeting_you, rom, 0x4cd0d) ||
        !load_song(&loaded.stage_clear, rom, 0x4536b) ||
        !load_song(&loaded.stage_tally, rom, 0x4d34c) ||
        !load_song(&loaded.invincibility, rom, 0x48c96) ||
        !load_effect(&loaded.shield, rom, 0x56a40) ||
        !load_effect(&loaded.tally_complete, rom, 0x56cca) ||
        !load_effect(&loaded.boss_hit, rom, 0x5656b) ||
        !load_effect(&loaded.bomb_drop, rom, 0x56425) || !load_effect(&loaded.bomb, rom, 0x56000) ||
        !load_effect(&loaded.wall_smash, rom, 0x565a0) ||
        !load_effect(&loaded.travel_platform, rom, 0x56a22) ||
        !load_effect(&loaded.bell, rom, 0x5683a) ||
        !load_effect(&loaded.marina_switch_move, rom, 0x56dd8) ||
        !load_effect(&loaded.electric, rom, 0x567fd) ||
        !load_effect(&loaded.arena_arrival, rom, 0x56da6) ||
        !load_effect(&loaded.arena_blink, rom, 0x56983) ||
        !load_effect(&loaded.transport_move, rom, 0x56e45) ||
        !load_effect(&loaded.transport_loop, rom, 0x5707b) ||
        !load_effect(&loaded.transport_stop, rom, 0x56f00) ||
        !load_song(&loaded.arena_bright, rom, 0x44220) ||
        !load_effect(&loaded.arena_clock, rom, 0x562df) ||
        !load_effect(&loaded.arena_marker, rom, 0x564bf) ||
        !load_effect(&loaded.enemy_break, rom, 0x56531) ||
        !load_effect(&loaded.launcher_compress, rom, 0x569b1) ||
        !load_effect(&loaded.launcher_launch, rom, 0x569df) ||
        !load_song(&loaded.arena_dark, rom, 0x4509c) ||
        !load_song(&loaded.tachy_touch, rom, 0x4bbff) ||
        !load_song(&loaded.tribute, rom, 0x50000) ||
        !load_song(&loaded.destructive_power, rom, 0x509ac) ||
        !load_song(&loaded.just_another_day, rom, 0x50c6a) ||
        !load_song(&loaded.roulette, rom, 0x4c44e) ||
        !load_song(&loaded.roulette_result, rom, 0x5400b) ||
        !load_song(&loaded.save_selection, rom, 0x4d0ef) ||
        !load_song(&loaded.practice, rom, 0x48a39) ||
        !load_song(&loaded.partner_release, rom, 0x4d53f) ||
        !load_song(&loaded.metal_encounter, rom, 0x4e33d) ||
        !load_song(&loaded.practice_tutorial, rom, 0x4836a) ||
        !load_song(&loaded.tutorial_return, rom, 0x40000) ||
        !load_song(&loaded.mechanical_dance, rom, 0x4915d) ||
        !load_song(&loaded.from_party_to_party, rom, 0x4d81d) ||
        !load_song(&loaded.tube_panic, rom, 0x4951d) ||
        !load_effect(&loaded.barrier_bounce, rom, 0x563ca) ||
        !load_effect(&loaded.hurt, rom, 0x5605b) ||
        !load_effect(&loaded.special_sphere, rom, 0x56c6e) ||
        !load_effect(&loaded.special_failure, rom, 0x56b0e) ||
        !load_effect(&loaded.special_fall, rom, 0x56754) ||
        !load_effect(&loaded.special_success, rom, 0x56bf6) ||
        !load_effect(&loaded.checkpoint, rom, 0x56174) ||
        !load_effect(&loaded.error, rom, 0x562b3) ||
        !load_effect(&loaded.menu_move, rom, 0x56aa8) || !load_effect(&loaded.jump, rom, 0x56c97) ||
        !load_effect(&loaded.ring_left, rom, 0x5609c) ||
        !load_effect(&loaded.ring_right, rom, 0x56eeb) ||
        !load_effect(&loaded.partner_throw, rom, 0x5665a) ||
        !load_effect(&loaded.platform_break, rom, 0x5619e) ||
        !load_effect(&loaded.spring, rom, 0x5611b) ||
        !load_effect(&loaded.bonus_ring, rom, 0x566df) ||
        !load_effect(&loaded.special_ring, rom, 0x56239) ||
        !load_effect(&loaded.signpost, rom, 0x56603) || !load_effect(&loaded.warp, rom, 0x5704e) ||
        !load_effect(&loaded.skid, rom, 0x56028) || !load_effect(&loaded.climb, rom, 0x566b5) ||
        !load_effect(&loaded.metal_dash, rom, 0x56317) ||
        !load_effect(&loaded.capsule_shake, rom, 0x5638d) ||
        !load_effect(&loaded.capsule_collapse, rom, 0x56d45) ||
        !load_effect(&loaded.capsule_open, rom, 0x56e18) ||
        !load_effect(&loaded.catcher_move, rom, 0x56356) ||
        !load_effect(&loaded.catcher_start, rom, 0x5679c) ||
        !load_effect(&loaded.switch_click, rom, 0x5682d) ||
        !load_effect(&loaded.capsule_expand, rom, 0x56d79) ||
        !load_effect(&loaded.stand_swap, rom, 0x56e7b) ||
        !load_effect(&loaded.catcher_stop, rom, 0x56ea8) ||
        !load_effect(&loaded.roulette_tick, rom, 0x563aa) ||
        !load_effect(&loaded.cart_move, rom, 0x568ad) ||
        !load_effect(&loaded.spindash, rom, 0x57010) ||
        !load_effect(&loaded.teleport, rom, 0x5647e) ||
        !load_effect(&loaded.monitor_break, rom, 0x560ca) ||
        !load_effect(&loaded.grow, rom, 0x56b78) || !load_effect(&loaded.shrink, rom, 0x56b40)) {
        goto fail;
    }
    for (unsigned index = 0; index < 96; index++) {
        loaded.psg_frequencies[index] = (uint16_t)little_word(rom + 0x76443 + index * 2);
    }
    for (unsigned index = 0; index < 12; index++) {
        loaded.fm_frequencies[index] = (uint16_t)little_word(rom + 0x764eb + index * 2);
    }
    /* The driver reads the priority of every positive effect-range byte,
     * including the source bytes immediately following the named table. */
    unsigned priorities = little_word(rom + 0x76aae);
    if (priorities < 0x1000 || priorities > 0x2000 - sizeof(loaded.effect_priorities)) {
        goto fail;
    }
    memcpy(loaded.effect_priorities,
           rom + 0x76aae + priorities - 0x1000,
           sizeof(loaded.effect_priorities));
    for (unsigned index = 0; index < 14; index++) {
        unsigned first = little_word(rom + 0x76c08 + index * 2);
        unsigned end = index == 13 ? 0x1286 : little_word(rom + 0x76c0a + index * 2);
        if (first < 0x1176 || end <= first || end > 0x1286) {
            goto fail;
        }
        ChaotixVolumeEnvelope *envelope = &loaded.volume_envelopes[index];
        envelope->count = end - first;
        envelope->values = malloc(envelope->count);
        if (!envelope->values) {
            goto fail;
        }
        memcpy(envelope->values, rom + 0x76aae + first - 0x1000, envelope->count);
    }
    /* PSG envelope72 indexes beyond the named fourteen-entry table. The
     * unchanged table bytes0909 select this immutable driver-data span. */
    if (little_word(rom + 0x76c96) != 0x0909) {
        goto fail;
    }
    memcpy(loaded.encounter_noise_values, rom + 0x76473, 256);
    const unsigned loop_reads[6] = {1, 0xf6, 3, 0x79, 0x1d, 0xdf};
    for (unsigned index = 0; index < 6; index++) {
        loaded.encounter_noise_loop_targets[index] = rom[0x75b6a + loop_reads[index]];
    }
    *art = loaded;
    return true;

fail:
    chaotix_sound_art_destroy(&loaded);
    return false;
}

static void stop_voices(ChaotixSound *sound)
{
    for (unsigned index = 0; index < 6; index++) {
        sound->fm[index].keyed = false;
        for (unsigned operator_index = 0; operator_index < 4; operator_index++) {
            sound->fm[index].instrument.operators[operator_index].level = 127;
            sound->fm[index].instrument.operators[operator_index].sustain_level = 15;
            sound->fm[index].instrument.operators[operator_index].release = 15;
        }
    }
    for (unsigned index = 0; index < 3; index++) {
        sound->psg[index].attenuation = 15;
        sound->psg[index].volume_changed = true;
    }
    sound->noise_attenuation = 15;
    sound->noise_volume_changed = true;
}

void chaotix_sound_begin(ChaotixSound *sound)
{
    *sound = (ChaotixSound){0};
    sound->update_rate = 128;
    stop_voices(sound);
}

static void stop_sound(ChaotixSound *sound)
{
    memset(sound->requests, 0, sizeof(sound->requests));
    sound->queued_request = 0;
    sound->current_priority = 0;
    sound->communication = 0;
    sound->song = NULL;
    sound->tempo = 0;
    sound->tempo_counter = 0;
    sound->fade_timer = 0;
    sound->fade_delay = 0;
    sound->fade_delay_timer = 0;
    sound->fm_fade_volume = 0;
    /* StopSound clears the send flag, but its channel values are outside
     * the cleared variable range and survive until a transfer takes them. */
    sound->sample_send_count = 0;
    memset(sound->music, 0, sizeof(sound->music));
    memset(sound->fm_effects, 0, sizeof(sound->fm_effects));
    memset(sound->psg_effects, 0, sizeof(sound->psg_effects));
    memset(sound->effects, 0, sizeof(sound->effects));
    stop_voices(sound);
}

void chaotix_sound_start_music(ChaotixSound *sound, const ChaotixMusicSong *song)
{
    stop_sound(sound);
    sound->song = song;
    sound->tempo = song->tempo;
    sound->tempo_counter = song->tempo;
    for (unsigned index = 0; index < 13; index++) {
        const ChaotixMusicTrackData *data = &song->tracks[index];
        sound->music[index] = (ChaotixSoundTrack){
            .channel_type = index < 3   ? index
                            : index < 6 ? index + 1
                            : index < 9 ? 0x80 + (index - 6) * 32
                                        : 0x18 + (index - 9) * 2,
            .command = data->first_command,
            .transpose = data->transpose,
            .volume = data->volume,
            .vibrato_envelope = data->vibrato_envelope,
            .instrument = data->instrument,
            .tempo_divider = song->tempo_divider,
            .duration_timer = 1,
            .pan_ams_fms = 0xc0,
            .playing = true,
        };
    }
}

void chaotix_sound_advance_tempo(ChaotixSound *sound)
{
    for (unsigned index = 0; index < 6; index++) {
        sound->fm[index].retrigger = false;
    }
    for (unsigned index = 0; index < 3; index++) {
        sound->psg[index].frequency_changed = false;
        sound->psg[index].volume_changed = false;
    }
    sound->noise_mode_changed = false;
    sound->noise_volume_changed = false;
    unsigned counter = sound->tempo_counter + sound->tempo;
    sound->tempo_counter = (uint8_t)counter;
    if (counter > 255) {
        for (unsigned index = 0; index < 13; index++) {
            sound->music[index].duration_timer++;
        }
    }
}

static int signed_byte(uint8_t value)
{
    return value < 128 ? value : (int)value - 256;
}

static void mute_track(ChaotixSound *sound, ChaotixSoundTrack *track, unsigned index)
{
    track->volume_ended = true;
    if (track->overridden) {
        return;
    }
    if (index >= 6 && index < 9) {
        sound->psg[index - 6].attenuation = 15;
        sound->psg[index - 6].volume_changed = true;
        if (track->noise_enabled) {
            sound->noise_attenuation = 15;
            sound->noise_volume_changed = true;
        }
    }
}

static bool set_fm_volume(ChaotixSound *sound,
                          const ChaotixSoundData *data,
                          const ChaotixSoundTrack *track,
                          unsigned index)
{
    if (track->overridden) {
        return true;
    }
    if (track->instrument >= data->instrument_count) {
        return false;
    }
    const ChaotixFmInstrument *instrument = &data->instruments[track->instrument];
    for (unsigned operator_index = 0; operator_index < 4; operator_index++) {
        const ChaotixFmOperator *source = &instrument->operators[operator_index];
        unsigned level = source->level;
        if (source->output) {
            /* The original adds to a byte with its carrier bit set, then
             * clamps when the sign bit clears. Preserve byte overflow. */
            uint8_t sum = (uint8_t)(level + 128 + track->volume);
            if (!(sum & 128)) {
                sum = 255;
            }
            sum = (uint8_t)(sum + sound->fm_fade_volume);
            level = sum & 128 ? sum & 127 : 127;
        }
        sound->fm[index].instrument.operators[operator_index].level = (uint8_t)level;
    }
    return true;
}

bool chaotix_sound_update_fade(ChaotixSound *sound)
{
    if (!sound->fade_timer || --sound->fade_delay_timer) {
        return true;
    }
    sound->fade_delay_timer = sound->fade_delay;
    if (!--sound->fade_timer) {
        stop_sound(sound);
        return true;
    }
    sound->fm_fade_volume++;
    for (unsigned index = 0; index < 6; index++) {
        const ChaotixSoundTrack *track = &sound->music[index];
        if (track->playing && !set_fm_volume(sound, &sound->song->data, track, index)) {
            return false;
        }
    }
    return true;
}

static void fade_out_sound(ChaotixSound *sound)
{
    sound->fade_timer = 0x28;
    sound->fade_delay = 6;
    sound->fade_delay_timer = 6;
    /* StopPsgTracks clears the first two PSG tracks' flags, leaving their
     * counters and instruments intact. PSG3 still runs after the mute. */
    for (unsigned index = 6; index < 8; index++) {
        ChaotixSoundTrack *track = &sound->music[index];
        track->playing = false;
        track->overridden = false;
        track->legato = false;
        track->volume_ended = false;
        track->vibrato_ended = false;
        track->noise_enabled = false;
    }
    for (unsigned index = 0; index < 3; index++) {
        sound->psg[index].attenuation = 15;
        sound->psg[index].volume_changed = true;
    }
    sound->noise_attenuation = 15;
    sound->noise_volume_changed = true;
}

void chaotix_sound_pause(ChaotixSound *sound, bool paused)
{
    if (paused) {
        /* MuteSound calls MutePsg, which clears the selected request. */
        sound->queued_request = 0;
        for (unsigned index = 0; index < 6; index++) {
            sound->fm[index].pan_ams_fms = 0;
            sound->fm[index].keyed = false;
        }
        for (unsigned index = 0; index < 3; index++) {
            sound->psg[index].attenuation = 15;
            sound->psg[index].volume_changed = true;
        }
        sound->noise_attenuation = 15;
        sound->noise_volume_changed = true;
        return;
    }
    if (sound->fade_timer) {
        stop_sound(sound);
        return;
    }
    for (unsigned index = 0; index < 6; index++) {
        const ChaotixSoundTrack *track = &sound->music[index];
        if (track->playing && !track->overridden) {
            sound->fm[index].pan_ams_fms =
                sound->force_mono ? track->pan_ams_fms | 0xc0 : track->pan_ams_fms;
        }
    }
    for (unsigned slot = 0; slot < 3; slot++) {
        const ChaotixSoundTrack *track = &sound->fm_effects[slot];
        if (track->playing) {
            sound->fm[slot + 3].pan_ams_fms =
                sound->force_mono ? track->pan_ams_fms | 0xc0 : track->pan_ams_fms;
        }
    }
}

static void start_effect(ChaotixSound *sound, const ChaotixSoundEffect *effect)
{
    for (unsigned entry = 0; entry < effect->track_count; entry++) {
        unsigned index = effect->tracks[entry].channel;
        unsigned slot = index < 6 ? index - 3 : index - 4;
        const ChaotixMusicTrackData *data = &effect->tracks[entry].track;
        ChaotixSoundTrack *track =
            index < 6 ? &sound->fm_effects[slot] : &sound->psg_effects[index - 7];
        sound->music[index].overridden = true;
        sound->effects[slot] = effect;
        *track = (ChaotixSoundTrack){
            .channel_type = index < 6 ? index + 1 : 0x80 + (index - 6) * 32,
            .command = data->first_command,
            .transpose = data->transpose,
            .volume = data->volume,
            .tempo_divider = effect->tempo_divider,
            .duration_timer = 1,
            .pan_ams_fms = 0xc0,
            .playing = true,
        };
        if (index < 6) {
            sound->fm[index].keyed = false;
        } else {
            sound->psg[index - 6].attenuation = 15;
            sound->psg[index - 6].volume_changed = true;
            sound->noise_attenuation = 15;
            sound->noise_volume_changed = true;
        }
    }
}

void chaotix_sound_queue(ChaotixSound *sound, uint8_t request)
{
    /* The 68000 comparison is signed: F0..FF commands take this branch too. */
    if (request < 0x2a || request >= 128) {
        sound->update_rate = 128;
        for (unsigned slot = 0; slot < 3; slot++) {
            sound->requests[slot] = request;
        }
        return;
    }
    for (unsigned slot = 0; slot < 3; slot++) {
        if (!sound->requests[slot]) {
            sound->requests[slot] = request;
            return;
        }
    }
}

bool chaotix_sound_play_stage_music(ChaotixSound *sound,
                                    uint8_t *current_song,
                                    uint16_t attraction,
                                    uint16_t level,
                                    uint16_t raw_time_of_day)
{
    if (!sound || !current_song || (attraction >= 7 && level > 6)) {
        return false;
    }

    uint8_t request;
    if (attraction < 7) {
        /* Original byte table8F6ED0; ordinary stages do not vary by time. */
        static const uint8_t attraction_music[] = {5, 3, 7, 2, 4, 1, 0x11};
        request = attraction_music[attraction];
    } else if (!level) {
        request = (uint8_t)(9 + ((raw_time_of_day & 6) >> 1));
    } else {
        /* The final two selectors deliberately request the F1 stop command. */
        static const uint8_t entrance_music[] = {0x1b, 0x24, 0x1a, 0x14, 0xf1, 0xf1};
        request = entrance_music[level - 1];
    }

    *current_song = request;
    chaotix_sound_queue(sound, request);
    return true;
}

void chaotix_sound_select_request(ChaotixSound *sound, const ChaotixSoundArt *art)
{
    for (unsigned slot = 0; slot < 3; slot++) {
        unsigned request = sound->requests[slot];
        sound->requests[slot] = 0;
        if (!request) {
            continue;
        }
        if (request < 0x2a || request >= 128) {
            sound->queued_request = (uint8_t)request;
            sound->current_priority = 0;
            memset(sound->requests, 0, sizeof(sound->requests));
            return;
        }
        unsigned priority = art->effect_priorities[request - 0x2a];
        if (priority >= sound->current_priority) {
            sound->queued_request = (uint8_t)request;
            sound->current_priority = (uint8_t)priority;
        }
    }
}

bool chaotix_sound_interrupt_phase(ChaotixSound *sound)
{
    unsigned counter = sound->update_counter + sound->update_rate;
    sound->update_counter = (uint8_t)counter;
    return counter > 255;
}

void chaotix_sound_request_pause(ChaotixSound *sound, bool paused)
{
    sound->pause = paused ? CHAOTIX_SOUND_PAUSE_REQUESTED : CHAOTIX_SOUND_RESUME_REQUESTED;
}

bool chaotix_sound_request(ChaotixSound *sound, const ChaotixSoundArt *art, unsigned request)
{
    /* This is the selected request, after queue priority processing. */
    if (request) {
        sound->queued_request = 0;
    }
    if (request >= 0xf0 && request < 0xff) {
        sound->current_priority = 0;
    }
    switch (request) {
    case 0x21:
        chaotix_sound_start_music(sound, &art->decision);
        return true;
    case 0x3e:
        start_effect(sound, &art->effect_3e);
        return true;
    case 0x44:
        start_effect(sound, &art->effect_44);
        return true;
    case 0x4c:
        start_effect(sound, &art->effect_4c);
        return true;
    case 0x4e:
        start_effect(sound, &art->effect_4e);
        return true;
    case 0x4f:
        start_effect(sound, &art->effect_4f);
        return true;
    case 0x57:
        start_effect(sound, &art->effect_57);
        return true;
    case 0x5d:
        start_effect(sound, &art->effect_5d);
        return true;
    case 0x6b:
        start_effect(sound, &art->effect_6b);
        return true;
    case 0:
        return true;
    case 0x01:
        /* PlayMusic selects bank 18 and pointer 8000 from the original
         * tables at 76AC0/76AE9: cartridge song header 40000. */
        chaotix_sound_start_music(sound, &art->tutorial_return);
        return true;
    case 0x02:
        chaotix_sound_start_music(sound, &art->techno_tower);
        return true;
    case 0x03:
        chaotix_sound_start_music(sound, &art->speed_slider);
        return true;
    case 0x04:
        chaotix_sound_start_music(sound, &art->marina_madness);
        return true;
    case 0x05:
        chaotix_sound_start_music(sound, &art->botanic_base);
        return true;
    case 0x06:
        /* Arena activation selects bank18/pointerC220: song header44220. */
        chaotix_sound_start_music(sound, &art->arena_bright);
        return true;
    case 0x07:
        /* Amazing Arena begins with its lights off. PlayMusic selects the
         * original song header4509C from the request tables. */
        chaotix_sound_start_music(sound, &art->arena_dark);
        return true;
    case 0x08:
        chaotix_sound_start_music(sound, &art->stage_clear);
        return true;
    case 0x09:
        /* PlayStageMusic selects these four World Entrance songs from the
         * raw time-of-day word: 09 + ((time_of_day & 6) >> 1). */
        chaotix_sound_start_music(sound, &art->walkin);
        return true;
    case 0x0a:
        chaotix_sound_start_music(sound, &art->hyper_hyper);
        return true;
    case 0x0b:
        chaotix_sound_start_music(sound, &art->evening_star);
        return true;
    case 0x0c:
        chaotix_sound_start_music(sound, &art->moonrise);
        return true;
    case 0x0d:
        chaotix_sound_start_music(sound, &art->introduction);
        return true;
    case 0x0e:
        chaotix_sound_start_music(sound, &art->title);
        return true;
    case 0x0f:
        /* PlayMusic selects bank 19/header 8000 from tables 76AC0/76AE9.
         * The character-selection song is owned with the other decoded music. */
        chaotix_sound_start_music(sound, &art->take_off);
        return true;
    case 0x11:
        chaotix_sound_start_music(sound, &art->practice);
        return true;
    case 0x10:
        chaotix_sound_start_music(sound, &art->practice_tutorial);
        return true;
    case 0x12:
        /* The invincibility monitor requests bank19/header8C96. */
        chaotix_sound_start_music(sound, &art->invincibility);
        return true;
    case 0x13:
        chaotix_sound_start_music(sound, &art->mechanical_dance);
        return true;
    case 0x14:
        chaotix_sound_start_music(sound, &art->tube_panic);
        return true;
    case 0x15:
        chaotix_sound_start_music(sound, &art->techno_boss);
        return true;
    case 0x16:
        chaotix_sound_start_music(sound, &art->speed_boss);
        return true;
    case 0x17:
        chaotix_sound_start_music(sound, &art->marina_boss);
        return true;
    case 0x18:
        chaotix_sound_start_music(sound, &art->botanic_boss);
        return true;
    case 0x19:
        chaotix_sound_start_music(sound, &art->arena_boss);
        return true;
    case 0x23:
        chaotix_sound_start_music(sound, &art->boss_encounter);
        return true;
    case 0x1a:
        /* Bonus entry selects bank19/headerBBFF from76AC0/76AE9. */
        chaotix_sound_start_music(sound, &art->tachy_touch);
        return true;
    case 0x1b:
        chaotix_sound_start_music(sound, &art->roulette);
        return true;
    case 0x1c:
        chaotix_sound_start_music(sound, &art->world_boss);
        return true;
    case 0x1d:
        chaotix_sound_start_music(sound, &art->nice_meeting_you);
        return true;
    case 0x1e:
        chaotix_sound_start_music(sound, &art->save_selection);
        return true;
    case 0x1f:
        /* 890982 starts the score tally with bank19/header D34C. */
        chaotix_sound_start_music(sound, &art->stage_tally);
        return true;
    case 0x20:
        chaotix_sound_start_music(sound, &art->partner_release);
        return true;
    case 0x22:
        chaotix_sound_start_music(sound, &art->from_party_to_party);
        return true;
    case 0x24:
        chaotix_sound_start_music(sound, &art->stage_music_24);
        return true;
    case 0x25:
        chaotix_sound_start_music(sound, &art->metal_encounter);
        return true;
    /* MusicBanks/MusicIndex76AC0/76AE9 select bank1A and the three
     * original ending headers8000,89AC,8C6A. */
    case 0x26:
        chaotix_sound_start_music(sound, &art->tribute);
        return true;
    case 0x27:
        chaotix_sound_start_music(sound, &art->destructive_power);
        return true;
    case 0x28:
        chaotix_sound_start_music(sound, &art->just_another_day);
        return true;
    case 0x29:
        chaotix_sound_start_music(sound, &art->roulette_result);
        return true;
    case 0x2b:
        start_effect(sound, &art->skid);
        return true;
    case 0x2c:
        start_effect(sound, &art->hurt);
        return true;
    case 0x2d:
        start_effect(sound, &art->ring_left);
        return true;
    case 0x2e:
        start_effect(sound, &art->monitor_break);
        return true;
    case 0x2f:
        start_effect(sound, &art->spring);
        return true;
    case 0x47:
        start_effect(sound, &art->special_fall);
        return true;
    case 0x55:
        /* The original piston head requests table entry76B91 (bank1A:EA6D). */
        start_effect(sound, &art->world_piston_move);
        return true;
    case 0x5b:
        start_effect(sound, &art->world_boss_attack);
        return true;
    case 0x5c:
        start_effect(sound, &art->special_success);
        return true;
    case 0x58:
        start_effect(sound, &art->special_failure);
        return true;
    case 0x59:
        start_effect(sound, &art->shrink);
        return true;
    case 0x5a:
        start_effect(sound, &art->grow);
        return true;
    case 0x30:
        start_effect(sound, &art->checkpoint);
        return true;
    case 0x31:
        start_effect(sound, &art->platform_break);
        return true;
    case 0x46:
        start_effect(sound, &art->bonus_ring);
        return true;
    case 0x32:
        start_effect(sound, &art->rumble);
        return true;
    case 0x33:
        start_effect(sound, &art->special_ring);
        return true;
    case 0x34:
        start_effect(sound, &art->error);
        return true;
    case 0x36:
        start_effect(sound, &art->metal_dash);
        return true;
    case 0x38:
        start_effect(sound, &art->capsule_shake);
        return true;
    case 0x3a:
        start_effect(sound, &art->barrier_bounce);
        return true;
    case 0x42:
        start_effect(sound, &art->signpost);
        return true;
    case 0x43:
        start_effect(sound, &art->partner_throw);
        return true;
    case 0x45:
        start_effect(sound, &art->climb);
        return true;
    case 0x60:
        /* 8AB5C4 requests the original KACHING effect after counting. */
        start_effect(sound, &art->tally_complete);
        return true;
    case 0x56:
        start_effect(sound, &art->menu_move);
        return true;
    case 0x5e:
        start_effect(sound, &art->special_sphere);
        return true;
    case 0x5f:
        start_effect(sound, &art->jump);
        return true;
    case 0x61:
        start_effect(sound, &art->capsule_collapse);
        return true;
    case 0x65:
        start_effect(sound, &art->capsule_open);
        return true;
    case 0x69:
        start_effect(sound, &art->ring_right);
        return true;
    case 0x6d:
        start_effect(sound, &art->warp);
        return true;
    case 0x2a:
        start_effect(sound, &art->bomb);
        return true;
    case 0x41:
        start_effect(sound, &art->wall_smash);
        return true;
    case 0x3b:
        /* 8BCC90: phase-eight explosion requests SFX_BOMB_DROP. */
        start_effect(sound, &art->bomb_drop);
        return true;
    case 0x40:
        start_effect(sound, &art->boss_hit);
        return true;
    case 0x54:
        /* 8901D0: shield monitor reward, one FM6 track at56A40. */
        start_effect(sound, &art->shield);
        return true;
    case 0x53:
        start_effect(sound, &art->travel_platform);
        return true;
    case 0x50:
        /* Arena encounter5C requests this effect on each blink update. */
        start_effect(sound, &art->arena_blink);
        return true;
    case 0x63:
        /* Arena encounter58 requests this before each random arrival motion. */
        start_effect(sound, &art->arena_arrival);
        return true;
    case 0x49:
        /* 8B66B4: the Techno beam requests the original electric effect. */
        start_effect(sound, &art->electric);
        return true;
    case 0x4b:
        start_effect(sound, &art->bell);
        return true;
    case 0x64:
        /* 8A5906: the Marina switch begins its moving-room effect. */
        start_effect(sound, &art->marina_switch_move);
        return true;
    case 0x66:
        start_effect(sound, &art->transport_move);
        return true;
    case 0x6e:
        start_effect(sound, &art->transport_loop);
        return true;
    case 0x6a:
        /* Both original FM tracks contain only F2. They stop the transport
         * loop through the ordinary effect channel replacement path. */
        start_effect(sound, &art->transport_stop);
        return true;
    case 0x51:
        start_effect(sound, &art->launcher_compress);
        return true;
    case 0x52:
        start_effect(sound, &art->launcher_launch);
        return true;
    case 0x3f:
        start_effect(sound, &art->enemy_break);
        return true;
    case 0x3d:
        start_effect(sound, &art->arena_marker);
        return true;
    case 0x35:
        /* The running Arena clock uses effect table entryE2DF in bank1A. */
        start_effect(sound, &art->arena_clock);
        return true;
    case 0x37:
        start_effect(sound, &art->catcher_move);
        return true;
    case 0x48:
        start_effect(sound, &art->catcher_start);
        return true;
    case 0x4a:
        start_effect(sound, &art->switch_click);
        return true;
    case 0x62:
        start_effect(sound, &art->capsule_expand);
        return true;
    case 0x67:
        start_effect(sound, &art->stand_swap);
        return true;
    case 0x68:
        start_effect(sound, &art->catcher_stop);
        return true;
    case 0x39:
        start_effect(sound, &art->roulette_tick);
        return true;
    case 0x4d:
        start_effect(sound, &art->cart_move);
        return true;
    case 0x6c:
        start_effect(sound, &art->spindash);
        return true;
    case 0x3c:
        start_effect(sound, &art->teleport);
        return true;
    case 0xf0:
        fade_out_sound(sound);
        return true;
    case 0xf1:
        stop_sound(sound);
        return true;
    default:
        return false;
    }
}

static void prepare_vibrato(ChaotixSoundTrack *track)
{
    if (!(track->vibrato_envelope & 128) || track->legato) {
        return;
    }
    track->vibrato_wait = track->vibrato_parameters[0];
    track->vibrato_speed = track->vibrato_parameters[1];
    track->vibrato_delta = track->vibrato_parameters[2];
    track->vibrato_steps = track->vibrato_parameters[3] >> 1;
    track->vibrato_value = 0;
}

static bool update_pitch(ChaotixSoundTrack *track, bool psg, uint16_t *result)
{
    uint16_t pitch = (uint16_t)(track->frequency + signed_byte(track->portamento_speed));
    if (!psg) {
        unsigned within_octave = pitch & 0x7ff;
        if (within_octave <= 0x283) {
            pitch = (uint16_t)(pitch - 0x57b);
        } else if (within_octave > 0x508) {
            pitch = (uint16_t)(pitch + 0x57c);
        }
    }
    /* These songs use the original one-tick detune command, not the
     * persistent portamento mode. The base note therefore stays unchanged. */
    if (track->vibrato_envelope) {
        if (track->vibrato_envelope != 0x80) {
            return false;
        }
        if (!--track->vibrato_wait) {
            track->vibrato_wait++;
            if (!--track->vibrato_speed) {
                track->vibrato_speed = track->vibrato_parameters[1];
                track->vibrato_value =
                    (uint16_t)(track->vibrato_value + signed_byte(track->vibrato_delta));
            }
            pitch = (uint16_t)(pitch + track->vibrato_value);
            if (!--track->vibrato_steps) {
                track->vibrato_steps = track->vibrato_parameters[3];
                track->vibrato_delta = (uint8_t)-track->vibrato_delta;
            }
        }
    }
    *result = pitch;
    return true;
}

static bool update_psg_volume(ChaotixSound *sound,
                              const ChaotixSoundArt *art,
                              ChaotixSoundTrack *track,
                              unsigned index)
{
    unsigned envelope_volume = 0;
    if (track->instrument) {
        const uint8_t *values;
        size_t count;
        if (track->instrument <= 14) {
            const ChaotixVolumeEnvelope *envelope = &art->volume_envelopes[track->instrument - 1];
            values = envelope->values;
            count = envelope->count;
        } else if (track->instrument == 0x48) {
            values = art->encounter_noise_values;
            count = sizeof(art->encounter_noise_values);
        } else {
            return false;
        }
        for (;;) {
            if (track->volume_cursor >= count) {
                return false;
            }
            unsigned value = values[track->volume_cursor];
            if (value < 0x80) {
                track->volume_cursor++;
                envelope_volume = value;
                break;
            }
            if (value == 0x80) {
                track->volume_cursor = 0;
            } else if (value == 0x81) {
                track->volume_ended = true;
                return true;
            } else if (value == 0x83) {
                mute_track(sound, track, index);
                return true;
            } else {
                if (track->instrument != 0x48) {
                    return false;
                }
                /* ProcessVolumeEnvelope reads (cursor + 1), not a byte
                 * relative to the envelope. These are the six reachable
                 * immutable reads for the original envelope72. */
                unsigned loop;
                switch (track->volume_cursor) {
                case 0:
                    loop = 0;
                    break;
                case 245:
                    loop = 1;
                    break;
                case 2:
                    loop = 2;
                    break;
                case 120:
                    loop = 3;
                    break;
                case 28:
                    loop = 4;
                    break;
                case 222:
                    loop = 5;
                    break;
                default:
                    return false;
                }
                track->volume_cursor = art->encounter_noise_loop_targets[loop];
            }
        }
    }
    if (track->volume_ended) {
        return true;
    }
    uint8_t volume = (uint8_t)(track->volume + envelope_volume);
    if (volume & 16) {
        volume = 15;
    }
    if (track->noise_enabled) {
        sound->noise_attenuation = volume & 15;
        sound->noise_volume_changed = true;
    } else {
        sound->psg[index - 6].attenuation = volume & 15;
        sound->psg[index - 6].volume_changed = true;
    }
    return true;
}

static bool process_track_data(ChaotixSound *sound,
                               const ChaotixSoundArt *art,
                               const ChaotixSoundData *data,
                               ChaotixSoundTrack *track,
                               unsigned index,
                               ChaotixSoundSampleRequest *request)
{
    track->legato = false;
    if (index < 9) {
        track->volume_ended = false;
    }
    for (;;) {
        if (track->command >= data->command_count) {
            return false;
        }
        const ChaotixMusicCommand *command = &data->commands[track->command];
        track->command = command->next;
        if (index < 6 && !track->legato && !track->overridden &&
            (command->type == CHAOTIX_MUSIC_NOTE || command->type == CHAOTIX_MUSIC_DURATION)) {
            sound->fm[index].keyed = false;
            track->vibrato_ended = false;
        }
        switch (command->type) {
        case CHAOTIX_MUSIC_NOTE:
            track->note = command->parameters[0];
            if (index < 9) {
                if (track->note == 0x80) {
                    mute_track(sound, track, index);
                } else {
                    uint8_t note = (uint8_t)(track->note - 0x81 + track->transpose);
                    if (index < 6) {
                        track->frequency = art->fm_frequencies[note % 12] |
                                           (uint16_t)((uint8_t)((note / 12) * 8) << 8);
                    } else {
                        if (note >= 96) {
                            return false;
                        }
                        track->frequency = art->psg_frequencies[note];
                    }
                }
            }
            if (command->has_duration) {
                track->duration = command->parameters[1] * track->tempo_divider;
            }
            break;
        case CHAOTIX_MUSIC_DURATION:
            track->duration = command->parameters[0] * track->tempo_divider;
            break;
        case CHAOTIX_MUSIC_VOLUME:
            if (index < 6 || index >= 9) {
                track->volume += command->parameters[0];
                if (index < 6 && !set_fm_volume(sound, data, track, index)) {
                    return false;
                }
            }
            continue;
        case CHAOTIX_MUSIC_FM_PAN:
            track->pan_ams_fms = (track->pan_ams_fms & 0x3f) | command->parameters[0];
            if (index >= 6) {
                return false;
            }
            if (!track->overridden) {
                sound->fm[index].pan_ams_fms =
                    sound->force_mono ? track->pan_ams_fms | 0xc0 : track->pan_ams_fms;
            }
            continue;
        case CHAOTIX_MUSIC_COMMUNICATION:
            /* E2 writes the global driver communication byte at1C16. */
            sound->communication = command->parameters[0];
            continue;
        case CHAOTIX_MUSIC_PORTAMENTO_SPEED:
            track->portamento_speed = command->parameters[0];
            continue;
        case CHAOTIX_MUSIC_STACCATO:
            track->staccato = command->parameters[0] * track->tempo_divider;
            track->staccato_timer = track->staccato;
            continue;
        case CHAOTIX_MUSIC_TRANSPOSE:
            track->transpose += command->parameters[0];
            continue;
        case CHAOTIX_MUSIC_VIBRATO:
            memcpy(track->vibrato_parameters, command->parameters, 4);
            track->vibrato_envelope = 0x80;
            continue;
        case CHAOTIX_MUSIC_VIBRATO_MODE:
            /* F4 changes only the mode byte; spring uses zero to disable its
             * preceding F0 vibrato without clearing the accumulated state. */
            track->vibrato_envelope = command->parameters[0];
            continue;
        case CHAOTIX_MUSIC_FM_INSTRUMENT:
            if (index < 6) {
                track->instrument = command->parameters[0];
                if (track->instrument >= data->instrument_count) {
                    return false;
                }
                const ChaotixFmInstrument *instrument = &data->instruments[track->instrument];
                /* WriteFmTrack returns before loading the value when an effect
                 * owns this channel. SetFmInstrumentRegs stores that returned
                 * accumulator, which still contains the B0 register number. */
                track->algorithm_feedback =
                    track->overridden ? 0xb0 : instrument->algorithm_feedback;
                if (!track->overridden) {
                    sound->fm[index].instrument = *instrument;
                    sound->fm[index].pan_ams_fms =
                        sound->force_mono ? track->pan_ams_fms | 0xc0 : track->pan_ams_fms;
                }
                if (!set_fm_volume(sound, data, track, index)) {
                    return false;
                }
            }
            continue;
        case CHAOTIX_MUSIC_PSG_INSTRUMENT:
            if (index >= 6 && index < 9) {
                track->instrument = command->parameters[0];
            }
            continue;
        case CHAOTIX_MUSIC_PSG_VOLUME:
            if (index >= 6 && index < 9) {
                track->volume_ended = false;
                track->volume_cursor--;
                uint8_t volume = (uint8_t)(track->volume + command->parameters[0]);
                track->volume = volume < 15 ? volume : 15;
            }
            continue;
        case CHAOTIX_MUSIC_PSG_NOISE:
            if (index < 6 || index >= 9) {
                return false;
            }
            sound->psg[2].attenuation = 15;
            sound->psg[2].volume_changed = true;
            track->noise_mode = command->parameters[0];
            track->noise_enabled = track->noise_mode != 0;
            if (track->noise_enabled) {
                sound->noise_mode = track->noise_mode & 7;
                sound->noise_mode_changed = true;
            } else {
                sound->noise_attenuation = 15;
                sound->noise_volume_changed = true;
            }
            continue;
        case CHAOTIX_MUSIC_LEGATO:
            track->legato = true;
            continue;
        case CHAOTIX_MUSIC_TEMPO:
            /* FF00/TrackCmd_Tempo resets both the increment and accumulator.
             * Following tracks see the new tempo on the next driver tick. */
            sound->tempo = command->parameters[1];
            sound->tempo_counter = command->parameters[1];
            continue;
        case CHAOTIX_MUSIC_TEMPO_DIVIDER:
            track->tempo_divider = command->parameters[0];
            continue;
        case CHAOTIX_MUSIC_JUMP:
            track->command = command->target;
            continue;
        case CHAOTIX_MUSIC_LOOP: {
            unsigned index = command->parameters[0];
            if (index >= 4) {
                return false;
            }
            if (!track->loops[index]) {
                track->loops[index] = command->parameters[1];
            }
            if (--track->loops[index]) {
                track->command = command->target;
            }
            continue;
        }
        case CHAOTIX_MUSIC_CALL:
            if (track->call_depth == 3) {
                return false;
            }
            track->return_commands[track->call_depth++] = command->next;
            track->command = command->target;
            continue;
        case CHAOTIX_MUSIC_RETURN:
            if (!track->call_depth) {
                return false;
            }
            track->command = track->return_commands[--track->call_depth];
            continue;
        case CHAOTIX_MUSIC_STOP:
            track->playing = false;
            if (index >= 6 && index < 9) {
                /* TrackCmd_Stop calls GetSfxTrack even for a music track.
                 * That helper mutes this PSG tone and the noise channel. */
                sound->psg[index - 6].attenuation = 15;
                sound->psg[index - 6].volume_changed = true;
                sound->noise_attenuation = 15;
                sound->noise_volume_changed = true;
            }
            if (index < 6 && !track->legato && !track->overridden) {
                sound->fm[index].keyed = false;
                track->vibrato_ended = false;
            }
            return true;
        default:
            /* Reject commands whose original behavior is not ported. */
            return false;
        }
        track->duration_timer = track->duration;
        if (index < 9) {
            if (!track->legato) {
                /* The driver reuses the vibrato speed/value bytes as
                 * envelope cursor/multiplier storage. These are its resets. */
                track->vibrato_speed = 0;
                track->vibrato_value &= 0xff00;
                track->volume_cursor = 0;
                track->staccato_timer = track->staccato;
            }
            return true;
        }
        ChaotixSoundSampleRequest *pending = &sound->pending_samples[index - 9];
        if (track->note != 0x80) {
            pending->left_level = track->volume >> 4;
            pending->right_level = track->volume & 15;
        }
        if (!track->legato && track->note > 0x80) {
            unsigned sample = track->note - 0x81;
            if (sample >= CHAOTIX_PCM_SAMPLES) {
                return false;
            }
            *request = (ChaotixSoundSampleRequest){
                .play = track->volume || sample,
                .sample = (uint8_t)sample,
                .left_level = track->volume >> 4,
                .right_level = track->volume & 15,
            };
            pending->sample = (uint8_t)sample;
        }
        /* A rest retains both fields; legato changes volume but keeps the
         * queued sample ID. These writes accumulate until the MD takes them. */
        pending->play = pending->sample || pending->left_level || pending->right_level;
        return true;
    }
}

static bool update_track(ChaotixSound *sound,
                         const ChaotixSoundArt *art,
                         const ChaotixSoundData *data,
                         ChaotixSoundTrack *track,
                         unsigned index,
                         ChaotixSoundSampleRequest *request)
{
    if (!track->playing) {
        return true;
    }
    bool new_note = --track->duration_timer == 0;
    if (new_note) {
        if (!process_track_data(sound, art, data, track, index, request)) {
            return false;
        }
    }
    if (index >= 9 || !track->playing) {
        return true;
    }
    if (new_note) {
        if (track->volume_ended) {
            return true;
        }
        prepare_vibrato(track);
    } else {
        if (index < 6 && track->volume_ended) {
            return true;
        }
        if (track->staccato_timer && !--track->staccato_timer) {
            if (index >= 6) {
                mute_track(sound, track, index);
            } else if (!track->legato && !track->overridden) {
                sound->fm[index].keyed = false;
                track->vibrato_ended = false;
            }
            return true;
        }
        if (index < 6 && track->vibrato_ended) {
            return true;
        }
    }
    uint16_t frequency;
    if (!update_pitch(track, index >= 6, &frequency)) {
        return false;
    }
    if (index < 6) {
        if (track->overridden) {
            return true;
        }
        ChaotixFmVoice *voice = &sound->fm[index];
        voice->frequency_number = frequency & 0x7ff;
        voice->octave = (frequency >> 11) & 7;
        if (new_note && track->frequency && !track->legato) {
            voice->retrigger = !voice->keyed;
            voice->keyed = true;
        }
    } else {
        if (track->overridden) {
            return true;
        }
        sound->psg[index - 6].divider = frequency;
        sound->psg[index - 6].frequency_changed = true;
        if (!update_psg_volume(sound, art, track, index)) {
            return false;
        }
    }
    return true;
}

bool chaotix_sound_update_music(ChaotixSound *sound,
                                const ChaotixSoundArt *art,
                                ChaotixSoundSampleRequest requests[4])
{
    memset(requests, 0, sizeof(*requests) * 4);
    if (!sound->song) {
        return true;
    }
    for (unsigned index = 0; index < 13; index++) {
        ChaotixSoundSampleRequest *request = index >= 9 ? &requests[index - 9] : NULL;
        if (!update_track(sound, art, &sound->song->data, &sound->music[index], index, request)) {
            return false;
        }
    }
    return true;
}

bool chaotix_sound_update_effects(ChaotixSound *sound, const ChaotixSoundArt *art)
{
    for (unsigned slot = 0; slot < 5; slot++) {
        ChaotixSoundTrack *track =
            slot < 3 ? &sound->fm_effects[slot] : &sound->psg_effects[slot - 3];
        if (!track->playing) {
            continue;
        }
        unsigned index = slot < 3 ? slot + 3 : slot + 4;
        const ChaotixSoundEffect *effect = sound->effects[slot];
        if (!update_track(sound, art, &effect->data, track, index, NULL)) {
            return false;
        }
        if (!track->playing) {
            /* TrackCmd_Stop returns the channel to the still-advancing
             * music track. Restoring its instrument does not key it on. */
            sound->current_priority = 0;
            ChaotixSoundTrack *music = &sound->music[index];
            music->overridden = false;
            if (index >= 6) {
                /* GetSfxTrack mutes the released tone and noise channels.
                 * The music update later in this tick restores its output. */
                sound->psg[index - 6].attenuation = 15;
                sound->psg[index - 6].volume_changed = true;
                sound->noise_attenuation = 15;
                sound->noise_volume_changed = true;
                if (music->noise_enabled && (music->noise_mode & 128)) {
                    sound->noise_mode = music->noise_mode & 7;
                    sound->noise_mode_changed = true;
                }
            } else if (music->playing) {
                const ChaotixSoundData *data = &sound->song->data;
                if (music->instrument >= data->instrument_count) {
                    return false;
                }
                const ChaotixFmInstrument *instrument = &data->instruments[music->instrument];
                /* TrackCmd_Stop calls SetFmInstrumentRegs for the released
                 * music owner. That also writes its saved algorithm byte,
                 * even when the song has not selected an instrument yet. */
                music->algorithm_feedback = instrument->algorithm_feedback;
                sound->fm[index].instrument = *instrument;
                sound->fm[index].pan_ams_fms =
                    sound->force_mono ? music->pan_ams_fms | 0xc0 : music->pan_ams_fms;
                if (!set_fm_volume(sound, data, music, index)) {
                    return false;
                }
            }
        }
    }
    return true;
}

bool chaotix_sound_update(ChaotixSound *sound,
                          const ChaotixSoundArt *art,
                          ChaotixSoundSampleRequest requests[4])
{
    memset(requests, 0, 4 * sizeof(*requests));
    if (sound->pause == CHAOTIX_SOUND_PAUSE_REQUESTED) {
        chaotix_sound_pause(sound, true);
        sound->pause = CHAOTIX_SOUND_PAUSED;
        return true;
    }
    if (sound->pause == CHAOTIX_SOUND_PAUSED) {
        return true;
    }
    if (sound->pause == CHAOTIX_SOUND_RESUME_REQUESTED) {
        sound->pause = CHAOTIX_SOUND_RUNNING;
        chaotix_sound_pause(sound, false);
    }
    chaotix_sound_advance_tempo(sound);
    if (!chaotix_sound_update_fade(sound) ||
        !chaotix_sound_request(sound, art, sound->queued_request) ||
        !chaotix_sound_update_effects(sound, art)) {
        return false;
    }
    if (sound->song && !chaotix_sound_update_music(sound, art, requests)) {
        return false;
    }
    chaotix_sound_send_samples(sound);
    return true;
}

void chaotix_sound_send_samples(ChaotixSound *sound)
{
    /* SendPwmSamples uses DEC, not a boolean store. Preserve its wrap. */
    sound->sample_send_count--;
}

void chaotix_sound_discard_samples(ChaotixSound *sound)
{
    memset(sound->pending_samples, 0, sizeof(sound->pending_samples));
    sound->sample_send_count = 0;
}

bool chaotix_sound_take_samples(ChaotixSound *sound, ChaotixSoundSampleRequest requests[4])
{
    if (!sound->sample_send_count) {
        return false;
    }
    memcpy(requests, sound->pending_samples, sizeof(sound->pending_samples));
    chaotix_sound_discard_samples(sound);
    return true;
}
