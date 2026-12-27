; ===========================================================================
; DCRSDK Edition: OPTIONS on the title menu
;
; 68000 version of src/dcrsdk_title_menu.c. The cursor goes 1 PLAYER,
; COMPETITION, OPTIONS, then SOUND TEST if that is unlocked. OPTIONS has its own
; line, or shares a second page with SOUND TEST. PRESS START comes before it, flashing,
; until Start has been pressed once since the edition selector.
; ===========================================================================

; Title_screen_option values. 0-2 are the original game's.
TITLE_ONE_PLAYER =	0
TITLE_COMPETITION =	1
TITLE_SOUND_TEST =	2
TITLE_OPTIONS =		3

TITLE_SONIC3 =		1			; an OPT_TITLE_SCREEN value. The others are with their screens

ArtTile_Title_Options =	ArtTile_Title_Menu+$2F	; after the 47 tiles of the menu's own text
ArtTile_Title_PressStart = ArtTile_Title_Options+$13
title_cheat_place =	$30			; object variables: how much of the CHEATS code is in,
title_flash =		$31			; and frames of PRESS START

; =============== S U B R O U T I N E =======================================
; Called while the title screen loads, after its menu text art.

DCRSDK_TitleSetup:
		tst.b	(DCRSDK_options+OPT_EDITION).w
		beq.w	.nopause			; the original game's title
		move	sr,-(sp)
		move	#$2700,sr
		move.l	#vdpComm(tiles_to_bytes(ArtTile_Title_Options),VRAM,WRITE),(VDP_control_port).l
		bsr.s	DCRSDK_LoadTitleOptions
		move	(sp)+,sr
		bra.s	DCRSDK_TitleUnlocks

.nopause:
		rts
; ---------------------------------------------------------------------------

DCRSDK_LoadTitleOptions:
		lea	ArtUnc_TitleOptions(pc),a0
		lea	(VDP_data_port).l,a1
		move.w	#bytesToLcnt(ArtUnc_TitleOptions_End-ArtUnc_TitleOptions),d0

.art:
		move.l	(a0)+,(a1)
		dbf	d0,.art
		rts
; ---------------------------------------------------------------------------

DCRSDK_TitleUnlocks:
		; The unlocks set the flags that the original codes do. While one is off its
		; flag is left alone, so the code still works.
		tst.b	(DCRSDK_options+OPT_SOUND_TEST).w
		beq.s	.nosoundtest
		move.w	#$101,(Level_select_flag).w	; and Slow_motion_flag

.nosoundtest:
		tst.b	(DCRSDK_options+OPT_DEBUG_MODE).w
		beq.s	.nodebug
		move.w	#$101,(Debug_cheat_flag).w
		move.b	#1,(Slow_motion_flag).w

.nodebug:
		tst.b	(DCRSDK_options+OPT_PAUSE_CONTROLS).w
		beq.s	.done
		move.b	#1,(Slow_motion_flag).w

.done:
		rts
; End of function DCRSDK_TitleSetup

; ---------------------------------------------------------------------------
; Replaces Obj_TitleSelection

Obj_DCRSDKTitleSelection:
		tst.b	(DCRSDK_options+OPT_EDITION).w
		bne.s	.dcrsdk
		move.l	#Obj_TitleSelection,(a0)
		jmp	(Obj_TitleSelection).l
; ---------------------------------------------------------------------------

.dcrsdk:
		move.w	#$F0,x_pos(a0)
		move.w	#$140,y_pos(a0)
		move.l	#Map_DCRSDKTitleSelection,mappings(a0)
		move.w	#make_art_tile(ArtTile_Title_Menu,2,1),art_tile(a0)
		bsr.w	DCRSDK_TitleStart
		move.l	#Obj_DCRSDKTitleSelection_Main,(a0)

Obj_DCRSDKTitleSelection_Main:
		bsr.s	DCRSDK_PressStart
		bne.s	.menu
		cmpi.l	#Obj_TitleBanner_Main,(Player_1).w	; not until the banner is still
		beq.s	.hidden
		bsr.s	DCRSDK_PressStartFlash		; (the prototype's: as soon as Sonic is there)
		bne.s	.hidden
		moveq	#5,d2
		bra.s	.frame

.hidden:
		rts
; ---------------------------------------------------------------------------

.menu:
		bsr.w	DCRSDK_TitleChoose
		moveq	#0,d2
		move.b	(Title_screen_option).w,d2
		cmpi.b	#TITLE_SOUND_TEST,d2
		blo.s	.frame
		beq.s	.soundtest
		moveq	#2,d2				; OPTIONS alone
		tst.b	(Level_select_flag).w
		beq.s	.frame
		moveq	#3,d2				; OPTIONS, above SOUND TEST
		bra.s	.frame

.soundtest:
		moveq	#4,d2

.frame:
		move.b	d2,mapping_frame(a0)
		jmp	(Draw_Sprite).l

; =============== S U B R O U T I N E =======================================
; Z clear if the menu is up, for the object that chooses, a0, on any title screen. If not,
; Start brings it up from the next frame, and the title does not see that press.

DCRSDK_PressStart:
		tst.b	(DCRSDK_title_started).w
		bne.s	.done
		move.b	(Ctrl_1_pressed).w,d0
		or.b	(Ctrl_2_pressed).w,d0
		bsr.w	DCRSDK_CheatsCode
		btst	#button_start,d0
		beq.s	.done
		st	(DCRSDK_title_started).w
		andi.b	#~button_start_mask&$FF,(Ctrl_1_pressed).w
		andi.b	#~button_start_mask&$FF,(Ctrl_2_pressed).w
		moveq	#signextendB(sfx_Starpost),d0
		jsr	(Play_SFX).l
		moveq	#0,d0

.done:
		rts
; End of function DCRSDK_PressStart

; =============== S U B R O U T I N E =======================================
; Z set if the words show this frame: 32 on, then 32 off

DCRSDK_PressStartFlash:
		addq.b	#1,title_flash(a0)
		btst	#5,title_flash(a0)
		rts
; End of function DCRSDK_PressStartFlash

; =============== S U B R O U T I N E =======================================
; a0 = the object that chooses, on any title screen: as it starts

DCRSDK_TitleStart:
		clr.b	(DCRSDK_amy).w			; only a start on Data Select or the level select is hers
		clr.b	title_cheat_place(a0)
		clr.b	title_flash(a0)
		cmpi.b	#TITLE_OPTIONS,(Title_screen_option).w
		beq.s	.keep				; back from the options screen
		andi.b	#1,(Title_screen_option).w

.keep:
		rts
; End of function DCRSDK_TitleStart

; =============== S U B R O U T I N E =======================================
; and each frame

DCRSDK_TitleChoose:
		move.b	(Ctrl_1_pressed).w,d0
		or.b	(Ctrl_2_pressed).w,d0
		bsr.w	DCRSDK_CheatsCode
		moveq	#0,d2
		move.b	(Title_screen_option).w,d2
		lea	DCRSDK_TitleOrder(pc),a1
		tst.b	(Level_select_flag).w
		beq.s	.locked
		addq.w	#8,a1

.locked:
		btst	#button_up,d0
		beq.s	.notup
		move.b	(a1,d2.w),d2

.notup:
		btst	#button_down,d0
		beq.s	.notdown
		move.b	4(a1,d2.w),d2

.notdown:
		move.b	d2,(Title_screen_option).w
		andi.b	#button_up_mask|button_down_mask,d0
		beq.s	.done
		moveq	#signextendB(sfx_Switch),d0
		jmp	(Play_SFX).l

.done:
		rts
; End of function DCRSDK_TitleChoose

; ---------------------------------------------------------------------------
; For each Title_screen_option value, the one above it, then the one below it
DCRSDK_TitleOrder:
		dc.b TITLE_OPTIONS, TITLE_ONE_PLAYER, TITLE_OPTIONS, TITLE_COMPETITION		; locked, up
		dc.b TITLE_COMPETITION, TITLE_OPTIONS, TITLE_ONE_PLAYER, TITLE_ONE_PLAYER	; locked, down
		dc.b TITLE_SOUND_TEST, TITLE_ONE_PLAYER, TITLE_OPTIONS, TITLE_COMPETITION	; unlocked, up
		dc.b TITLE_COMPETITION, TITLE_OPTIONS, TITLE_ONE_PLAYER, TITLE_SOUND_TEST	; unlocked, down

; =============== S U B R O U T I N E =======================================
; The code that shows the CHEATS page of the options, entered on the title screen.
; It is saved, so it is only needed once. d0 = buttons pressed, which it keeps.

DCRSDK_CheatsCode:
		btst	#0,(DCRSDK_options+OPT_CHEATS_UNLOCKED).w
		bne.s	.done
		tst.b	d0
		beq.s	.done
		lea	DCRSDK_CheatsCodeDat(pc),a1
		moveq	#0,d1
		move.b	title_cheat_place(a0),d1
		cmp.b	(a1,d1.w),d0
		beq.s	.right
		moveq	#0,d1
		cmp.b	(a1),d0				; a wrong button may still be the first one
		bne.s	.store

.right:
		addq.w	#1,d1
		tst.b	(a1,d1.w)
		bne.s	.store
		moveq	#0,d1
		addq.b	#1,(DCRSDK_options+OPT_CHEATS_UNLOCKED).w
		jsr	(DCRSDK_SaveOptions).l
		move.w	d0,-(sp)
		moveq	#signextendB(sfx_RingRight),d0
		jsr	(Play_SFX).l
		move.w	(sp)+,d0
		moveq	#0,d1

.store:
		move.b	d1,title_cheat_place(a0)

.done:
		rts
; End of function DCRSDK_CheatsCode

; ---------------------------------------------------------------------------
DCRSDK_CheatsCodeDat:
		dc.b button_up_mask, button_down_mask, button_left_mask, button_right_mask, 0
		even

Map_DCRSDKTitleSelection:
		dc.w Map_DCRSDKTitle_1P-Map_DCRSDKTitleSelection
		dc.w Map_DCRSDKTitle_Competition-Map_DCRSDKTitleSelection
		dc.w Map_DCRSDKTitle_Options-Map_DCRSDKTitleSelection
		dc.w Map_DCRSDKTitle_Options2-Map_DCRSDKTitleSelection
		dc.w Map_DCRSDKTitle_SoundTest-Map_DCRSDKTitleSelection
		dc.w Map_DCRSDKTitle_PressStart-Map_DCRSDKTitleSelection

; y, size, tile, x. $2000 is the next palette line, for the chosen word.
titleword macro y,tile
		dc.b y, $C
		dc.w tile, 0
		dc.b y, $C
		dc.w tile+4, $20
		dc.b y, $C
		dc.w tile+8, $40
	endm
titlearrow macro y
		dc.b y, 4
		dc.w $2024, -$14
	endm

Map_DCRSDKTitle_1P:
		dc.w 7
		titleword 0,$2000
		titleword $10,$000C
		titlearrow 0
Map_DCRSDKTitle_Competition:
		dc.w 7
		titleword 0,$0000
		titleword $10,$200C
		titlearrow $10
Map_DCRSDKTitle_Options:
		dc.w 4
		titleword 8,$202F
		titlearrow 8
Map_DCRSDKTitle_Options2:
		dc.w 7
		titleword 0,$202F
		titleword $10,$0018
		titlearrow 0
Map_DCRSDKTitle_SoundTest:
		dc.w 7
		titleword 0,$002F
		titleword $10,$2018
		titlearrow $10
Map_DCRSDKTitle_PressStart:
		dc.w 3
		titleword 0,$2000+ArtTile_Title_PressStart-ArtTile_Title_Menu

; ---------------------------------------------------------------------------
; "2026 DCRSDK" under the copyright line, in its style. The text art has an S but not
; the other letters, which follow OPTIONS.

Obj_DCRSDKTitleCredit:
		move.l	#Map_DCRSDKTitleCredit,mappings(a0)
		move.w	#make_art_tile(ArtTile_Title_Menu,3,1),art_tile(a0)
		move.w	#$158,x_pos(a0)
		move.w	#$14C+8,y_pos(a0)
		move.w	#$80,priority(a0)
		move.b	#$C,width_pixels(a0)
		move.b	#4,height_pixels(a0)
		move.l	#.draw,(a0)

.draw:
		jmp	(Draw_Sprite).l
; ---------------------------------------------------------------------------
Map_DCRSDKTitleCredit:
		dc.w .credit-Map_DCRSDKTitleCredit
.credit:
		dc.w 10
		dc.w 0, $3B, 0
		dc.w 0, $3C, 8
		dc.w 0, $3B, $10
		dc.w 0, $3D, $18
		dc.w 0, $3E, $28
		dc.w 0, $3F, $30
		dc.w 0, $40, $38
		dc.w 0, $2B, $40
		dc.w 0, $3E, $48
		dc.w 0, $41, $50

ArtUnc_TitleOptions:
		binclude "DCRSDK/Title Options.unc"
		; 2, 0, 6, D, C, R, K
		dc.l $0FFFFFF0, $FF1111FF, $FFFFF11F, $0FF111FF, $FF11FFF0, $F11FFFF0, $F111111F, $FFFFFFFF
		dc.l $0FFFFFF0, $FF1111FF, $F11FF11F, $F11FF11F, $F11FF11F, $F11FF11F, $FF1111FF, $0FFFFFF0
		dc.l $0FFFFFF0, $FF11111F, $F11FFFFF, $F11111FF, $F11FF11F, $F11FF11F, $FF1111FF, $0FFFFFF0
		dc.l $FFFFFF00, $F11111F0, $F11FF11F, $F11FF11F, $F11FF11F, $F11FF11F, $F11111FF, $FFFFFFF0
		dc.l $0FFFFFFF, $FF11111F, $F11FFFFF, $F11F0000, $F11F0000, $F11FFFFF, $FF11111F, $0FFFFFFF
		dc.l $FFFFFF00, $F11111F0, $F11FF11F, $F11111FF, $F11F11F0, $F11FF11F, $F11FF11F, $FFFFFFFF
		dc.l $FFFF0FFF, $F11FF11F, $F11F11FF, $F1111FF0, $F1111FF0, $F11F11FF, $F11FF11F, $FFFF0FFF
		binclude "DCRSDK/Title Press Start.unc"
ArtUnc_TitleOptions_End:
		even

; =============== S U B R O U T I N E =======================================
; DEMOS. The title screen is about to play Next_demo_number: 0 to 2 are Sonic 3's, 3 to
; 6 Sonic & Knuckles', the last its special stage. Keeps every register but d0.

DEMO_SONIC3 =	1				; OPT_DEMOS values
DEMO_SK =	2
DEMO_S3_1103 =	3
DEMO_FIRST_SK =	3
DEMO_1103_FRAMES = 320+4500			; the prototype's 4500, and the Tornado, which only ours has first

DCRSDK_FirstDemo:
		move.w	(Next_demo_number).w,d0
		cmpi.b	#DEMO_SONIC3,(DCRSDK_options+OPT_DEMOS).w
		blo.s	.done
		beq.s	.sonic3
		cmpi.b	#DEMO_S3_1103,(DCRSDK_options+OPT_DEMOS).w
		beq.s	.first				; Angel Island's
		cmpi.w	#DEMO_FIRST_SK,d0
		bhs.s	.done
		move.w	#DEMO_FIRST_SK,(Next_demo_number).w
		rts
; ---------------------------------------------------------------------------

.sonic3:
		cmpi.w	#DEMO_FIRST_SK,d0
		blo.s	.done

.first:
		clr.w	(Next_demo_number).w

.done:
		rts
; End of function DCRSDK_FirstDemo

; =============== S U B R O U T I N E =======================================
; d0 = the demo's level, d1 = the demo S3&K would play next, for this to change.

DCRSDK_NextDemo:
		cmpi.b	#DEMO_SONIC3,(DCRSDK_options+OPT_DEMOS).w
		blo.s	.done
		beq.s	.sonic3
		cmpi.b	#DEMO_S3_1103,(DCRSDK_options+OPT_DEMOS).w
		beq.s	.first
		cmpi.w	#DEMO_FIRST_SK,d1
		bhs.s	.level
		moveq	#DEMO_FIRST_SK,d1

.level:
		cmpi.w	#$700,d0			; it starts from a star post
		bne.s	.done
		jmp	(Prep_MHZDemo).l
; ---------------------------------------------------------------------------

.sonic3:
		cmpi.w	#DEMO_FIRST_SK,d1
		blo.s	.done

.first:
		moveq	#0,d1

.done:
		rts
; End of function DCRSDK_NextDemo

; =============== S U B R O U T I N E =======================================
; As a demo starts: Demo_mode_flag is 2, not 1, for the Sonic 3 prototype 1103's: Angel
; Island from the surfboard on, until Sonic is lost at the spikes.

DCRSDK_DemoStart:
		move.w	#1,(Demo_mode_flag).w
		cmpi.b	#DEMO_S3_1103,(DCRSDK_options+OPT_DEMOS).w
		bne.s	.done
		addq.w	#1,(Demo_mode_flag).w

.done:
		rts
; End of function DCRSDK_DemoStart

; Its buttons: frames less one, and the buttons held for them (src/dcrsdk_demo_1103.inc)
DemoDat_1103:	binclude "DCRSDK/Demo 1103.bin"
		even
