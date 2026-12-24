# Dropdash Dreamcast R56: integrated edition selector

Read the updated DROPDASH_PORT.md edition-selector notes. Fully rebuilt
this port's local include/ and src/, including edition_menu.c, game.c,
vanilla-mode move/art/title/credits changes and embedded user-logo data.
Original platform/dreamcast untouched. No implementation changes made
while building. Selector runs once before SEGA and keeps its selection
outside emulated RAM until power-off.

Copied defaults retained: LTO=1 MODE=native RENDER=pvr PVR_OPERATORS=1
HUD=1 PROF=1 STREAM_GUARD=1 MUSIC=prerender SFX=prerender CONT_SFX=1
LRZ_SHIMMER=0 AUDIO=on DEBUG=0. Universal /pc-/cd-/sd asset roots,
VMU artwork/save handling, loader exit and prior port fixes retained.

Fresh menu SFX host check passed: two ring-cursor requests (33) and the
EnterSS confirmation (AF) all start hardware samples in the startup bank.
The user's notes document separate 700-frame PVR runs for both edition
choices; those full gameplay/pixel runs were not repeated here.

Outputs: s3k-dc-dropdash-r56-editions.elf;
s3k-dc-dropdash-r56-editions.cdi (unpadded -N);
s3k-dc-dropdash-r56-dcload-full.zip (complete assets, no launcher).
Hardware edition-menu/gameplay testing remains pending.
