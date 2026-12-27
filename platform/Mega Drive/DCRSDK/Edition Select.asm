; ===========================================================================
; DCRSDK Edition: the edition selector
;
; 68000 version of src/edition_menu.c. Shown once at startup, before the SEGA
; screen, and again after a reset. ORIGINAL EDITION runs the game as it was: every
; setting takes the value that does nothing, the title has no OPTIONS, and what is
; saved is left alone. DCRSDK EDITION uses the settings in SRAM. The choice is saved,
; and the next startup begins on it. CREDITS (DCRSDK/Credits Screen.asm) comes back here.
; ===========================================================================

EDITION_ORIGINAL =	0				; OPT_EDITION values
EDITION_DCRSDK =	1

ES_TILE_LOGO =		$200
ES_TILE_KNUCKLES =	$300
ES_ORIGINAL_ROW =	11
ES_DCRSDK_ROW =		16
ES_CREDITS_ROW =	21
ES_CREDITS =		2				; the choice after those

ES_choice =		OM_page				; word

estext macro row,str
		dc.w (OM_SCREEN_COLUMNS-STRLEN(str))/2, row
		opttext str
		even
	endm

DCRSDK_EditionSelect:
		clr.l	(Save_pointer).w		; where it is now, a reset leaves these
		clr.w	(Emerald_flicker_flag).w
		clr.b	(DCRSDK_keep_music).w
		clr.b	(DCRSDK_title_started).w		; the next title asks for Start again
		clr.w	(Current_zone_and_act).w	; a reset leaves it, and in the emerald room and the
							; ending the fade would start from white
		moveq	#0,d0
		move.b	(DCRSDK_options+OPT_EDITION).w,d0
		move.w	d0,-(sp)			; keep the last choice for the end

.open:
		move.w	d0,-(sp)
		jsr	(OM_SetUpScreen).l
		move.w	(sp)+,(ES_choice).l

		; the logo
		move.l	#vdpComm(tiles_to_bytes(ES_TILE_LOGO),VRAM,WRITE),(VDP_control_port).l
		lea	(ArtKos_EditionLogo).l,a0
		lea	(RAM_start).l,a1
		jsr	(Kos_Decomp).l
		lea	(RAM_start).l,a0
		lea	(VDP_data_port).l,a1
		move.w	#bytesToLcnt(tiles_to_bytes(120)),d0

.art:
		move.l	(a0)+,(a1)
		dbf	d0,.art
		move.l	#vdpComm(tiles_to_bytes(ES_TILE_KNUCKLES),VRAM,WRITE),(VDP_control_port).l
		lea	(ArtNem_Title_ANDKnuckles).l,a0
		jsr	(Nem_Decomp).l
		lea	(Pal_TitleSonicD+$60).l,a0	; its colours, in a line the menu does not use
		lea	(Target_palette_line_2).w,a1
		moveq	#bytesToLcnt($20),d0

.palette:
		move.l	(a0)+,(a1)+
		dbf	d0,.palette

		jsr	(Init_SpriteTable).l
		lea	(Sprite_table).w,a1
		moveq	#0,d3				; sprites so far
		lea	Map_EditionLogo(pc),a0
		move.w	#137,d1
		move.w	#make_art_tile(ES_TILE_LOGO,1,1),d2
		bsr.w	ES_DrawPieces
		lea	(Map_TitleANDKnuckles).l,a0
		adda.w	(a0),a0
		move.w	#194,d1
		move.w	#make_art_tile(ES_TILE_KNUCKLES,1,1),d2
		bsr.w	ES_DrawPieces
		clr.b	-5(a1)				; the last one

		lea	ES_Text(pc),a0

.text:
		move.w	(a0)+,d0
		bmi.s	.drawn
		move.w	(a0)+,d1
		moveq	#0,d3
		bsr.w	ES_DrawText
		move.w	a0,d0
		andi.w	#1,d0
		adda.w	d0,a0
		bra.s	.text

.drawn:
		bsr.w	ES_DrawChoices
		move	#$2300,sr

		moveq	#signextendB(mus_Continue),d0
		jsr	(Play_Music).l
		move.b	#VInt_ID_16,(V_int_routine).w
		jsr	(Wait_VSync).l
		move.w	(VDP_reg_1_command).w,d0
		ori.b	#$40,d0
		move.w	d0,(VDP_control_port).l		; display on
		jsr	(Pal_FadeFromBlack).l

.loop:
		move.b	#VInt_ID_16,(V_int_routine).w
		jsr	(Wait_VSync).l
		lea	(AniPLC_SONICMILES).l,a2
		jsr	(AnimateTiles_DoAniPLC).l
		move.b	(Ctrl_1_pressed).w,d0
		or.b	(Ctrl_2_pressed).w,d0
		move.b	d0,d1
		andi.b	#button_A_mask|button_B_mask|button_C_mask|button_start_mask,d1
		bne.s	.chosen
		andi.b	#button_up_mask|button_down_mask,d0
		beq.s	.loop
		move.w	(ES_choice).l,d1
		btst	#button_up,d0
		beq.s	.down
		subq.w	#1,d1
		bpl.s	.moved
		moveq	#ES_CREDITS,d1
		bra.s	.moved

.down:
		addq.w	#1,d1
		cmpi.w	#ES_CREDITS,d1
		bls.s	.moved
		moveq	#0,d1

.moved:
		move.w	d1,(ES_choice).l
		move	#$2700,sr
		bsr.w	ES_DrawChoices
		move	#$2300,sr
		moveq	#signextendB(sfx_RingRight),d0
		jsr	(Play_SFX).l
		bra.s	.loop
; ---------------------------------------------------------------------------

.chosen:
		moveq	#signextendB(sfx_EnterSS),d0
		jsr	(Play_SFX).l
		moveq	#signextendB(cmd_FadeOut),d0
		jsr	(Play_Music).l
		move.w	(ES_choice).l,d0
		cmpi.w	#ES_CREDITS,d0
		bne.s	.edition			; the title fades this out, as it starts
		move.w	d0,-(sp)
		jsr	(Pal_FadeToBlack).l
		jsr	(DCRSDK_CreditsScreen).l
		move.w	(sp)+,d0
		bra.w	.open
; ---------------------------------------------------------------------------

.edition:
		move.w	(sp)+,d1
		cmp.w	d0,d1
		beq.s	.saved
		move.b	d0,(DCRSDK_options+OPT_EDITION).w
		clr.w	(DCRSDK_last_zone_and_act).w	; the Original Edition leaves these alone
		clr.w	(DCRSDK_origins_shown).w
		clr.w	(DCRSDK_idle_clock).w
		clr.b	(DCRSDK_peelout_active).w
		clr.b	(DCRSDK_dropdash_charge).w
		clr.b	(DCRSDK_dash_sound).w
		move.w	d0,-(sp)
		jsr	(DCRSDK_SaveOptions).l
		move.w	(sp)+,d0

.saved:
		tst.w	d0
		bne.s	.done

; The original game. 0 is what each setting has for that, but for two.
		lea	(DCRSDK_options).w,a0
		moveq	#DCRSDK_OPTION_SLOTS-1,d0

.clear:
		clr.b	(a0)+
		dbf	d0,.clear
		move.b	#1,(DCRSDK_options+OPT_INSTA_SHIELD).w
		move.b	#2,(DCRSDK_options+OPT_ALL_CLEAR).w
		clr.b	(Level_select_flag).w		; the DCRSDK Edition's unlocks last through a reset
		clr.b	(Slow_motion_flag).w
		clr.w	(Debug_cheat_flag).w

.done:
		jsr	(DCRSDK_LoadCodes).l
		rts
; End of function DCRSDK_EditionSelect

; =============== S U B R O U T I N E =======================================
; Adds the mapping frame at a0 to the sprite table at a1, at y d1 and the middle of the
; screen, with art tile d2. d3 = sprites so far.

ES_DrawPieces:
		move.w	(a0)+,d0
		subq.w	#1,d0

.piece:
		move.b	(a0)+,d4
		ext.w	d4
		add.w	d1,d4
		move.w	d4,(a1)+
		move.b	(a0)+,(a1)+			; size
		addq.w	#1,d3
		move.b	d3,(a1)+			; link
		move.w	(a0)+,d4
		add.w	d2,d4
		move.w	d4,(a1)+
		move.w	(a0)+,d4
		addi.w	#$80+320/2,d4
		move.w	d4,(a1)+
		dbf	d0,.piece
		rts
; End of function ES_DrawPieces

; =============== S U B R O U T I N E =======================================
; The two editions and CREDITS, the chosen one lit. Interrupts must be off.

ES_DrawChoices:
		lea	ES_Choices(pc),a3
		moveq	#0,d7

.next:
		moveq	#0,d3
		movea.l	a3,a0
		adda.w	(a3),a0
		cmp.w	(ES_choice).l,d7
		bne.s	.draw
		move.w	#palette_line_3,d3
		movea.l	a3,a0
		adda.w	2(a3),a0

.draw:
		move.w	(a0)+,d0
		move.w	(a0)+,d1
		bsr.w	ES_DrawText
		addq.w	#4,a3
		addq.w	#1,d7
		cmpi.w	#ES_CREDITS,d7
		bls.s	.next
		rts
; End of function ES_DrawChoices

; =============== S U B R O U T I N E =======================================
; The options screen's OM_DrawText, straight to plane A. Interrupts must be off.

ES_DrawText:
		lea	(VDP_data_port).l,a5
		moveq	#0,d4
		move.w	d1,d4
		lsl.w	#7,d4
		add.w	d0,d4
		add.w	d0,d4
		swap	d4
		addi.l	#vdpComm(VRAM_Plane_A_Name_Table,VRAM,WRITE),d4
		move.l	d4,(VDP_control_port).l

.letter:
		moveq	#0,d5
		move.b	(a0)+,d5
		bmi.s	.done
		add.w	d3,d5
		move.w	d5,(a5)
		bra.s	.letter

.done:
		rts
; End of function ES_DrawText

; ---------------------------------------------------------------------------
ES_Choices:
		dc.w ES_Original-ES_Choices, ES_OriginalLit-ES_Choices
ES_Choices2:
		dc.w ES_Dcrsdk-ES_Choices2, ES_DcrsdkLit-ES_Choices2
ES_Choices3:
		dc.w ES_Credits-ES_Choices3, ES_CreditsLit-ES_Choices3
ES_Original:	estext ES_ORIGINAL_ROW,"  ORIGINAL EDITION  "
ES_OriginalLit:	estext ES_ORIGINAL_ROW,"* ORIGINAL EDITION *"
ES_Dcrsdk:	estext ES_DCRSDK_ROW,"  DCRSDK EDITION  "
ES_DcrsdkLit:	estext ES_DCRSDK_ROW,"* DCRSDK EDITION *"

ES_Credits:	estext ES_CREDITS_ROW,"  CREDITS  "
ES_CreditsLit:	estext ES_CREDITS_ROW,"* CREDITS *"

ES_Text:
		estext ES_ORIGINAL_ROW+2,"THE MEGA DRIVE EPIC AS YOU REMEMBER IT"
		estext ES_DCRSDK_ROW+2,"THE MEGA DRIVE EPIC PLUS EVEN MORE"
		estext 24,"UP OR DOWN TO SELECT"
		estext 26,"START OR FACE BUTTONS TO BEGIN"
		dc.w -1

Map_EditionLogo:
		dc.w 10
		dc.b    0,   $F,    0,    0,  $FF,  $B0
		dc.b    0,   $F,    0,  $10,  $FF,  $D0
		dc.b    0,   $F,    0,  $20,  $FF,  $F0
		dc.b    0,   $F,    0,  $30,    0,  $10
		dc.b    0,   $F,    0,  $40,    0,  $30
		dc.b  $20,   $D,    0,  $50,  $FF,  $B0
		dc.b  $20,   $D,    0,  $58,  $FF,  $D0
		dc.b  $20,   $D,    0,  $60,  $FF,  $F0
		dc.b  $20,   $D,    0,  $68,    0,  $10
		dc.b  $20,   $D,    0,  $70,    0,  $30

ArtKos_EditionLogo:
		binclude "DCRSDK/Edition Logo.kos"
		even
