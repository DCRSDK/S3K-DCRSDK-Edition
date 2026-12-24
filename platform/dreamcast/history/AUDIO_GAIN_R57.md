# R57: overall volume +6 dB

TVs found the port quiet. Every playback volume was already at the AICA's maximum (music stream 255,
effects 255), so the level has to come from the audio data.

## Change
`src/audio_mix.c`: the mixer's final gain is 3/4 (was 3/8): +6.02 dB. Music assets, effect stems and live
synthesis all come out of this mixer, so their balance is unchanged once all three are rebuilt.
* Measured with the new gain: loudest song 0B peaks at -2.2 dBFS (fast tempo) / -3.0 dBFS; median song peak about
  -7.3 dBFS; loudest effect stem -14.4 dBFS. No clipping, and music + effects summed on the AICA stays below full scale.
* +8 dB would also fit each song alone (loudest -1.0 dBFS) but leaves no room for effects on top: not used.

## Music: done here
All 106 music files re-rendered as PCM into disc/music (81 base + tempo copies, 9 extra fast copies already on the
disc, 16 SOUNDTRACK versions). The normal `make cdi` compresses them (compress_music.py), as last time.
`tools/build_music_bank.py` now lists the 9 extra fast copies (18 19 1A 1B 1C 1D 1F 25 26). music_manifest.json updated.

## Effects: to run in DreamSDK BEFORE the next build (needs wav2adpcm)
Until these are rebuilt, sampled effects stay at the old level and sound 6 dB quieter against the music.
Rebuild the host tools first so they link the new audio_mix.c (build_sfx.exe, render_sfx_extra, and the three
hosttest continuous utilities - see RENDER_CHANGES_R33.md / SFX_EXTRA.md for their build lines). Then:

    python3 tools/build_sfx_bank.py /path/to/wav2adpcm.exe
    python3 tools/build_sfx_extra.py <render_sfx_extra exe> /path/to/wav2adpcm.exe
    python3 tools/build_continuous.py
    python3 tools/build_sfx_store.py

Sample sizes do not change with level (ADPCM size follows length), so stage budgets and the store layout are unaffected.
