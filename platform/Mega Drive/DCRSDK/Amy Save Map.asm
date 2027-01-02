; Made by tools/build_amy_md.py

Map_SaveScreenAmy:	; Map_SaveScreen, and her picture and Metal Sonic's
		dc.w word_CE56-Map_SaveScreenAmy
		dc.w word_CE58-Map_SaveScreenAmy
		dc.w word_CEC6-Map_SaveScreenAmy
		dc.w word_CF1C-Map_SaveScreenAmy
		dc.w word_CF36-Map_SaveScreenAmy
		dc.w word_CF5C-Map_SaveScreenAmy
		dc.w word_CF6A-Map_SaveScreenAmy
		dc.w word_CF84-Map_SaveScreenAmy
		dc.w word_CF98-Map_SaveScreenAmy
		dc.w word_CFA6-Map_SaveScreenAmy
		dc.w word_CFAE-Map_SaveScreenAmy
		dc.w word_CFB6-Map_SaveScreenAmy
		dc.w word_CFBE-Map_SaveScreenAmy
		dc.w word_CFCC-Map_SaveScreenAmy
		dc.w word_CFE0-Map_SaveScreenAmy
		dc.w word_CFF4-Map_SaveScreenAmy
		dc.w word_D002-Map_SaveScreenAmy
		dc.w word_D00A-Map_SaveScreenAmy
		dc.w word_D012-Map_SaveScreenAmy
		dc.w word_D01A-Map_SaveScreenAmy
		dc.w word_D022-Map_SaveScreenAmy
		dc.w word_D02A-Map_SaveScreenAmy
		dc.w word_D032-Map_SaveScreenAmy
		dc.w word_D03A-Map_SaveScreenAmy
		dc.w word_D060-Map_SaveScreenAmy
		dc.w word_D086-Map_SaveScreenAmy
		dc.w word_D0AC-Map_SaveScreenAmy
		dc.w word_D0BA-Map_SaveScreenAmy
		dc.w word_D0E0-Map_SaveScreenAmy
		dc.w word_D0E8-Map_SaveScreenAmy
		dc.w word_D0F0-Map_SaveScreenAmy
		dc.w word_D0F8-Map_SaveScreenAmy
		dc.w word_D100-Map_SaveScreenAmy
		dc.w word_D108-Map_SaveScreenAmy
		dc.w word_D110-Map_SaveScreenAmy
		dc.w word_D118-Map_SaveScreenAmy
		dc.w .amy-Map_SaveScreenAmy
		dc.w .metal-Map_SaveScreenAmy
		dc.w .flash0-Map_SaveScreenAmy
		dc.w .flash1-Map_SaveScreenAmy
		dc.w .flash2-Map_SaveScreenAmy
		dc.w .flash3-Map_SaveScreenAmy
.amy:
		dc.b $00, $09, $DC, $01, $44, $FD, $FF, $F2, $DC, $01, $44, $FF, $FF, $FA
		dc.b $DC, $03, $45, $01, $00, $02, $DC, $03, $25, $05, $FF, $F2, $FC, $00
		dc.b $25, $09, $FF, $F2, $DC, $03, $25, $0A, $FF, $FA, $FC, $00, $25, $0E
		dc.b $FF, $FA, $DC, $03, $25, $0F, $00, $02, $FC, $00, $25, $13, $00, $02
.metal:
		dc.b $00, $08, $D8, $03, $22, $4B, $FF, $F0, $F8, $00, $22, $4F, $FF, $F0
		dc.b $D8, $03, $22, $50, $FF, $F8, $F8, $00, $22, $54, $FF, $F8, $D8, $03
		dc.b $22, $55, $00, $00, $F8, $00, $22, $59, $00, $00, $E0, $00, $22, $5A
		dc.b $00, $08, $F8, $00, $22, $5B, $00, $08
.flash0:
		dc.b $00, $01, $D8, $00, $41, $25, $00, $10
.flash1:
		dc.b $00, $01, $FF, $00, $41, $25, $FF, $F1
.flash2:
		dc.b $00, $01, $D8, $05, $42, $3B, $00, $0C
.flash3:
		dc.b $00, $01, $FF, $05, $C2, $3B, $FF, $ED
