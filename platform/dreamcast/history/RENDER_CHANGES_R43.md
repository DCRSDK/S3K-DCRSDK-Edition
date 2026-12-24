# R43: user Competition PVR edits

Read the updated RENDER_CHANGES_R38.md describing 64x64 plane folding for
Competition menus, race screens, records and results. Fully rebuilt current
SH-4 sources, with no renderer or gameplay changes made during packaging.

Flags: LTO=1 MODE=native RENDER=pvr PVR_OPERATORS=1 HUD=1 STREAM_GUARD=1
MUSIC=prerender SFX=prerender CONT_SFX=1. Retains the FM-tail fixes, VMU
save protection and artwork, universal /pc-/cd-/sd asset selection and
A+B+X+Y+Start exit. HUD starts hidden and toggles on Y.

Fresh renderer harness linked against existing host game objects: layout
262144 texels checked, zero wrong; rows 9 cases, zero bad; operator checks
256 targeted scenes, 72064 owned pixels, passed. User's R38 notes document
their separate Competition menu/race and wider regression runs.

Outputs: s3k-dc-r43-competition.elf, s3k-dc-hud-r43-competition.cdi (-N),
s3k-dc-r43-dcload-full.zip (no launcher). Includes complete current disc
assets, including sfx/store.s3s and all sfx_extra files. Archive checksums
and setup instructions included. Physical Competition testing pending.
