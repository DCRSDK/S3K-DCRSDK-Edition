# R38: competition mode on the PVR (64x64-cell planes)

## Finding
Competition races do not use interlace (register 12 stays $81). Everything refused was refused for one reason: 64x64-cell planes (register 16 = $11), which the 1024x256 plane texture layout did not hold. Affected: competition menu (mode 38), player select (3C/40), Time Attack (C0), race results (44), records (50), and the Balloon Park race itself (zone 0F), all previously software-rendered.

## Change (pvr_render.c / pvr_render.h)
A 64x64 plane is 512x512 texels, the same count as 128x32. It is folded into the existing texture: plane rows 256-511 sit beside rows 0-255 at x+512. Tile placement (decode_cell/mark_cell) uses cell (cx + 64*(cy>=32), cy mod 32), the identity for every plane of 32 rows or fewer. Quads stay in plane coordinates through emission and coverage trimming, then fold_plane_quads splits any quad crossing plane row 256 and maps it to texture coordinates. Per-row masks are sized for 64 rows. A full window still uses 32 rows. 128-row planes and 128x64 still refuse.

## Verification (host, every frame compared with the reference renderer, uploads simulated)
- Title -> competition menu -> Grand Prix -> Azure Lake: 1,300 frames, 0 refused (previously 300), 0 mismatches.
- Match Race into each stage, 600+ frames of race: Azure Lake 0E, Balloon Park 0F (64x64 in-race), Chrome Gadget 11, Desert Palace 10, Endless Mine 12: 0 refused, 0 mismatches.
- Time Attack menu (C0), Exit to title, race results (44) and records (50) entered from a live race (S3K_FORCE_MODE): 0 refused, 0 mismatches.
- Regression: synthetic fuzz 8,630 and column fuzz 9,000 cases, Data Select (352 visible), AIZ1 600, Blue Sphere with the production operator overlay (S3K_PVR_OPERATORS=1, as the frontend sets it): 600/600 native, 0 mismatches, layout/rows/coverage/animated-cells/operators, presenter check: all pass.

Harness: pvr_test.c gained S3K_PAD="frame:hexbuttons[:port],..." (menu navigation, both ports), S3K_FORCE_MODE="frame:mode" and S3K_TRACE_MODE=1 (mode/register log).

Two controllers: already supported - player 2 is the second controller found, same button mapping, read at the Mega Drive port-2 address.
