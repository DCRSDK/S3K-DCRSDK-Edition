# R36: VMU artwork

R35 renderer, dispatcher and audio retained. Native 16-colour ARGB4444
save icon and 4bpp pixels copied directly from the supplied ICONDATA.VMS.
LCD uses the exact supplied 48x32 mono.bmp, preserving its orientation and
black/white pixels. The BMP is an unusual two-palette-entry 8bpp file;
tools/build_vmu_art.py explicitly decodes its rows and palette.

vmu_art.h embeds all artwork, so no external icon files are needed.
One static LCD update per detected VMU, with presence checked every 64
frames; failed transfers retry on the next check. Boot also sets the LCD.

New/updated saves receive one BIOS icon. Existing SRAM payload and filename
are unchanged; existing saves get their icon on the next normal save.
The 1664-byte package remains within the existing 2048-byte read buffer.
No ICONDATA file is installed separately on the VMU.

Validation: every one of 1536 LCD pixels checked against raw BMP indices;
native colour icon matched color.bmp; both generated bitmaps confirmed in
the final ELF; original R35 ELF hash unchanged. SDK build passed and CDI
check verified all 117 audio assets. Physical BIOS/LCD appearance pending.

Build: make -s -j4 LTO=1 MODE=native RENDER=pvr PVR_OPERATORS=1 HUD=1
STREAM_GUARD=1 MUSIC=prerender SFX=prerender CONT_SFX=1
TARGET=s3k-dc-r36-vmu.elf BOOTBIN=s3k-dc-r36-vmu.bin
CDI=s3k-dc-hud-r36-vmu.cdi cdi (unpadded -N).
