; Made by tools/build_sk_title_md.py

Map_BSWords:
		dc.w .w0-Map_BSWords
		dc.w .w1-Map_BSWords
		dc.w .w2-Map_BSWords
		dc.w .w3-Map_BSWords
		dc.w .w4-Map_BSWords
.w0:	dc.w 7
		dc.w 1, BSMENU_ART_TILE+12, -32
		dc.w 1, BSMENU_ART_TILE+8, -16
		dc.w 1, ArtTile_BlueSphere_Misc+4, -8
		dc.w 1, ArtTile_BlueSphere_Misc+70, 0
		dc.w 1, ArtTile_BlueSphere_Misc+66, 8
		dc.w 1, ArtTile_BlueSphere_Misc+6, 16
		dc.w 1, ArtTile_BlueSphere_Misc+78, 24
.w1:	dc.w 11
		dc.w 1, ArtTile_BlueSphere_Misc+10, -44
		dc.w 1, ArtTile_BlueSphere_Misc+12, -36
		dc.w 1, ArtTile_BlueSphere_Misc+68, -28
		dc.w 1, BSMENU_ART_TILE+8, -20
		dc.w 1, ArtTile_BlueSphere_Misc+6, -12
		dc.w 1, ArtTile_BlueSphere_Misc+64, -4
		dc.w 1, ArtTile_BlueSphere_Misc+58, 4
		dc.w 1, ArtTile_BlueSphere_Misc+64, 12
		dc.w 1, ArtTile_BlueSphere_Misc+58, 20
		dc.w 1, ArtTile_BlueSphere_Misc+12, 28
		dc.w 1, BSMENU_ART_TILE+10, 36
.w2:	dc.w 7
		dc.w 1, ArtTile_BlueSphere_Misc+12, -28
		dc.w 1, BSMENU_ART_TILE+8, -20
		dc.w 1, ArtTile_BlueSphere_Misc+64, -12
		dc.w 1, ArtTile_BlueSphere_Misc+58, -4
		dc.w 1, ArtTile_BlueSphere_Misc+12, 4
		dc.w 1, BSMENU_ART_TILE+10, 12
		dc.w 1, ArtTile_BlueSphere_Misc+74, 20
.w3:	dc.w 9
		dc.w 1, ArtTile_BlueSphere_Misc+74, -40
		dc.w 1, ArtTile_BlueSphere_Misc+12, -32
		dc.w 1, ArtTile_BlueSphere_Misc+62, -24
		dc.w 1, BSMENU_ART_TILE+10, -16
		dc.w 1, ArtTile_BlueSphere_Misc+14, -8
		dc.w 1, ArtTile_BlueSphere_Misc+64, 8
		dc.w 1, ArtTile_BlueSphere_Misc+6, 16
		dc.w 1, ArtTile_BlueSphere_Misc+74, 24
		dc.w 1, ArtTile_BlueSphere_Misc+64, 32
.w4:	dc.w 10
		dc.w 1, BSMENU_ART_TILE+8, -44
		dc.w 1, ArtTile_BlueSphere_Misc+78, -36
		dc.w 1, ArtTile_BlueSphere_Misc+6, -28
		dc.w 1, ArtTile_BlueSphere_Misc+74, -20
		dc.w 1, ArtTile_BlueSphere_Misc+74, -12
		dc.w 1, ArtTile_BlueSphere_Misc+74, 4
		dc.w 1, ArtTile_BlueSphere_Misc+64, 12
		dc.w 1, ArtTile_BlueSphere_Misc+70, 20
		dc.w 1, ArtTile_BlueSphere_Misc+78, 28
		dc.w 1, ArtTile_BlueSphere_Misc+64, 36
ArtUnc_BSCredit:
		dc.l $0FFFFFF0, $FF1111FF, $FFFFF11F, $0FF111FF, $FF11FFF0, $F11FFFF0, $F111111F, $FFFFFFFF
		dc.l $0FFFFFF0, $FF1111FF, $F11FF11F, $F11FF11F, $F11FF11F, $F11FF11F, $FF1111FF, $0FFFFFF0
		dc.l $0FFFFFF0, $FF11111F, $F11FFFFF, $F11111FF, $F11FF11F, $F11FF11F, $FF1111FF, $0FFFFFF0
		dc.l $FFFFFF00, $F11111F0, $F11FF11F, $F11FF11F, $F11FF11F, $F11FF11F, $F11111FF, $FFFFFFF0
		dc.l $0FFFFFFF, $FF11111F, $F11FFFFF, $F11F0000, $F11F0000, $F11FFFFF, $FF11111F, $0FFFFFFF
		dc.l $FFFFFF00, $F11111F0, $F11FF11F, $F11111FF, $F11F11F0, $F11FF11F, $F11FF11F, $FFFFFFFF
		dc.l $FFFF0FFF, $F11FF11F, $F11F11FF, $F1111FF0, $F1111FF0, $F11F11FF, $F11FF11F, $FFFF0FFF
		dc.l $0FFFFFFF, $FF11111F, $F11FFFFF, $FF1111FF, $FFFFF11F, $FFFFF11F, $F11111FF, $FFFFFFF0
		dc.l $00000000, $11111E00, $111111E0, $11EE11E0, $11E011E0, $111111E0, $11111E00, $11EEEE00
		dc.l $11E00000, $11E00000, $11E00000, $EEE00000, $00000000, $00000000, $00000000, $00000000
		dc.l $00000000, $11E011E0, $111011E0, $111111E0, $111111E0, $11E111E0, $11EE11E0, $11E011E0
		dc.l $11E011E0, $11E011E0, $11E011E0, $EEE0EEE0, $00000000, $00000000, $00000000, $00000000
		dc.l $00000000, $0011E000, $0111E000, $1111E000, $EE11E000, $0011E000, $0011E000, $0011E000
		dc.l $0011E000, $0011E000, $0011E000, $00EEE000, $00000000, $00000000, $00000000, $00000000
