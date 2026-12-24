# Chaotix audio comparison with R32 performance work

Separate test disc: s3k-dc-chaotix-r32.cdi. Uses the current R32 game/renderer sources and the existing R3 whole-game sampled AICA backend, including its expanded embedded instrument bank and DAC starvation handling. No new synthesis approximation or bank change is introduced.

Build flags: LTO=1 MODE=native RENDER=pvr HUD=1 STREAM_GUARD=1 AUDIO=chaotix MUSIC=0 SFX=live. The Chaotix backend handles music and effects; the prerendered music/SFX banks are not selected. Native 240p, buffered PVR rendering, current dispatcher improvements and default-hidden HUD/Y toggle are retained. CDI is unpadded (-N).

The existing prerendered R32 CDI is unchanged. Hardware performance and audio quality, especially continuous airship/siren effects, remain to be compared. Existing sampled-bank coverage is broad but does not prove every gameplay transition has a matching patch.

Validation: SH-4 LTO build passed. Complete scrambled boot payload and ROM bytes verified in the CDI. Prerendered R32 disc hash remains unchanged. Artifact size/hash are in hosttest/chaotix-r32-artifacts.json. Hardware playback/performance has not yet been tested.
