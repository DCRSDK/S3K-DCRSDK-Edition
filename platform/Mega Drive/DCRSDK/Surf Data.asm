; Made by tools/build_surf_md.py from the C version's src/dcrsdk_intro_assets.c
; Art: iCloudius, "S3 Surfboard Sprites"

SurfArt_SonicS3:		; each frame's first tile
		dc.w 0, 34, 68, 106, 141, 176, 211, 238, 267, 292
Map_SurfSonicS3:
		dc.w .f0-Map_SurfSonicS3
		dc.w .f1-Map_SurfSonicS3
		dc.w .f2-Map_SurfSonicS3
		dc.w .f3-Map_SurfSonicS3
		dc.w .f4-Map_SurfSonicS3
		dc.w .f5-Map_SurfSonicS3
		dc.w .f6-Map_SurfSonicS3
		dc.w .f7-Map_SurfSonicS3
		dc.w .f8-Map_SurfSonicS3
		dc.w .f9-Map_SurfSonicS3
.f0:	dc.w 0
.f1:	dc.w 4
		dc.b $E8, $0E, $00, $00, $FF, $E0
		dc.b $00, $0E, $00, $0C, $FF, $E0
		dc.b $F0, $01, $00, $18, $00, $00
		dc.b $08, $0D, $00, $1A, $00, $00
.f2:	dc.w 4
		dc.b $E8, $0E, $00, $00, $FF, $E0
		dc.b $00, $0E, $00, $0C, $FF, $E0
		dc.b $F0, $01, $00, $18, $00, $00
		dc.b $08, $0D, $00, $1A, $00, $00
.f3:	dc.w 4
		dc.b $E7, $0E, $00, $00, $FF, $E0
		dc.b $FF, $0E, $00, $0C, $FF, $E0
		dc.b $F7, $04, $00, $18, $00, $00
		dc.b $FF, $0E, $00, $1A, $00, $00
.f4:	dc.w 4
		dc.b $E7, $0A, $00, $00, $FF, $E8
		dc.b $FF, $0E, $00, $09, $FF, $E0
		dc.b $F7, $04, $00, $15, $00, $00
		dc.b $FF, $0E, $00, $17, $00, $00
.f5:	dc.w 4
		dc.b $E7, $0A, $00, $00, $FF, $E8
		dc.b $FF, $0E, $00, $09, $FF, $E0
		dc.b $F7, $04, $00, $15, $00, $00
		dc.b $FF, $0E, $00, $17, $00, $00
.f6:	dc.w 4
		dc.b $E8, $0A, $00, $00, $FF, $E8
		dc.b $00, $0E, $00, $09, $FF, $E0
		dc.b $F8, $04, $00, $15, $00, $00
		dc.b $00, $0E, $00, $17, $00, $00
.f7:	dc.w 4
		dc.b $E5, $06, $00, $00, $FF, $EE
		dc.b $FD, $07, $00, $06, $FF, $EE
		dc.b $ED, $05, $00, $0E, $FF, $FE
		dc.b $FD, $0A, $00, $12, $FF, $FE
.f8:	dc.w 4
		dc.b $FC, $0B, $00, $00, $FF, $E8
		dc.b $EC, $05, $00, $0C, $FF, $F0
		dc.b $EC, $05, $00, $10, $00, $00
		dc.b $FC, $0A, $00, $14, $00, $00
.f9:	dc.w 4
		dc.b $E8, $02, $00, $00, $FF, $F2
		dc.b $08, $05, $00, $03, $FF, $EA
		dc.b $E8, $0A, $00, $07, $FF, $FA
		dc.b $00, $0A, $00, $10, $FF, $FA

SurfArt_BoardS3:		; each frame's first tile
		dc.w 292, 308, 329, 345, 365
Map_SurfBoardS3:
		dc.w .f0-Map_SurfBoardS3
		dc.w .f1-Map_SurfBoardS3
		dc.w .f2-Map_SurfBoardS3
		dc.w .f3-Map_SurfBoardS3
		dc.w .f4-Map_SurfBoardS3
.f0:	dc.w 0
.f1:	dc.w 3
		dc.b $00, $0D, $00, $00, $FF, $E0
		dc.b $00, $0C, $00, $08, $00, $00
		dc.b $F8, $0C, $00, $0C, $00, $00
.f2:	dc.w 3
		dc.b $FD, $07, $00, $00, $FF, $EC
		dc.b $FD, $05, $00, $08, $FF, $FC
		dc.b $E5, $0A, $00, $0C, $FF, $FC
.f3:	dc.w 5
		dc.b $E1, $06, $00, $00, $FF, $F0
		dc.b $F9, $03, $00, $06, $FF, $F8
		dc.b $19, $00, $00, $0A, $FF, $F8
		dc.b $F9, $03, $00, $0B, $00, $00
		dc.b $19, $00, $00, $0F, $00, $00
.f4:	dc.w 4
		dc.b $EC, $09, $00, $00, $FF, $E6
		dc.b $FC, $00, $00, $06, $FF, $F6
		dc.b $F4, $00, $00, $07, $FF, $FE
		dc.b $FC, $0E, $00, $08, $FF, $FE

