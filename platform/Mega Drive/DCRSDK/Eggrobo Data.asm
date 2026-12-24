; Made by DCRSDK/tools/build_eggrobo_md.py: first tile and words of each pose
Eggrobo_Poses:
		dc.w $0, 128
		dc.w $8, 128
		dc.w $10, 128
		dc.w $18, 128
		dc.w $20, 128
		dc.w $28, 128
		dc.w $30, 128
		dc.w $38, 128
		dc.w $40, 448
		dc.w $5c, 448
		dc.w $78, 448
		dc.w $94, 448
		dc.w $b0, 608
		dc.w $d6, 400
		dc.w $ef, 544
		dc.w $111, 384
		dc.w $129, 608
		dc.w $14f, 400
		dc.w $168, 528
Map_OriginsEggHead:
		dc.w .pose0-Map_OriginsEggHead
		dc.w .pose1-Map_OriginsEggHead
		dc.w .pose2-Map_OriginsEggHead
		dc.w .pose3-Map_OriginsEggHead
.pose0:		dc.w 1
		dc.b $F8, $0D, $00, $00, $FF, $F1
.pose1:		dc.w 1
		dc.b $F9, $0D, $00, $00, $FF, $F1
.pose2:		dc.w 1
		dc.b $F8, $0D, $00, $00, $FF, $F1
.pose3:		dc.w 1
		dc.b $F8, $0D, $00, $00, $FF, $F1
Map_OriginsEggFBZHead:
		dc.w .pose0-Map_OriginsEggFBZHead
		dc.w .pose1-Map_OriginsEggFBZHead
		dc.w .pose2-Map_OriginsEggFBZHead
		dc.w .pose3-Map_OriginsEggFBZHead
.pose0:		dc.w 1
		dc.b $F8, $0D, $00, $00, $FF, $F0
.pose1:		dc.w 1
		dc.b $F8, $0D, $00, $00, $FF, $F0
.pose2:		dc.w 1
		dc.b $F8, $0D, $00, $00, $FF, $F0
.pose3:		dc.w 1
		dc.b $F8, $0D, $00, $00, $FF, $F0
Map_OriginsEggStand:
		dc.w .pose0-Map_OriginsEggStand
		dc.w .pose1-Map_OriginsEggStand
		dc.w .pose2-Map_OriginsEggStand
		dc.w .pose3-Map_OriginsEggStand
.pose0:		dc.w 2
		dc.b $E4, $0F, $00, $00, $FF, $F0
		dc.b $04, $0E, $00, $10, $FF, $F0
.pose1:		dc.w 2
		dc.b $E4, $0F, $00, $00, $FF, $F0
		dc.b $04, $0E, $00, $10, $FF, $F0
.pose2:		dc.w 2
		dc.b $E4, $0F, $00, $00, $FF, $F0
		dc.b $04, $0E, $00, $10, $FF, $F0
.pose3:		dc.w 2
		dc.b $E4, $0F, $00, $00, $FF, $F0
		dc.b $04, $0E, $00, $10, $FF, $F0
Map_OriginsEggRun:
		dc.w .pose0-Map_OriginsEggRun
		dc.w .pose1-Map_OriginsEggRun
		dc.w .pose2-Map_OriginsEggRun
		dc.w .pose3-Map_OriginsEggRun
		dc.w .pose4-Map_OriginsEggRun
		dc.w .pose5-Map_OriginsEggRun
		dc.w .pose6-Map_OriginsEggRun
.pose0:		dc.w 4
		dc.b $E9, $0B, $00, $00, $FF, $EA
		dc.b $E9, $0B, $00, $0C, $00, $02
		dc.b $09, $0D, $00, $18, $FF, $E2
		dc.b $09, $09, $00, $20, $00, $02
.pose1:		dc.w 2
		dc.b $E8, $0F, $00, $00, $FF, $F0
		dc.b $08, $0A, $00, $10, $FF, $F0
.pose2:		dc.w 4
		dc.b $E9, $0F, $00, $00, $FF, $EE
		dc.b $E9, $03, $00, $10, $00, $0E
		dc.b $09, $0E, $00, $14, $FF, $EE
		dc.b $11, $01, $00, $20, $00, $0E
.pose3:		dc.w 2
		dc.b $E9, $0F, $00, $00, $FF, $F0
		dc.b $09, $0D, $00, $10, $FF, $F0
.pose4:		dc.w 4
		dc.b $E8, $0B, $00, $00, $FF, $EA
		dc.b $E8, $0B, $00, $0C, $00, $02
		dc.b $08, $0D, $00, $18, $FF, $E2
		dc.b $08, $09, $00, $20, $00, $02
.pose5:		dc.w 2
		dc.b $E8, $0F, $00, $00, $FF, $F0
		dc.b $08, $0A, $00, $10, $FF, $F0
.pose6:		dc.w 4
		dc.b $E8, $0F, $00, $00, $FF, $EE
		dc.b $F0, $02, $00, $10, $00, $0E
		dc.b $08, $0E, $00, $13, $FF, $EE
		dc.b $10, $01, $00, $1F, $00, $0E
