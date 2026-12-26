; ===========================================================================
; DCRSDK Edition: the level select, with HALFWAY POINT, ENDING, CREDITS, BONUS 3 and
; SOUND TEST split into MUSIC and SOUNDS
;
; 68000 version of src/dcrsdk_level_select_words.c and src/dcrsdk_sound_test.c. There are
; not rows enough on the plane for all the lines, so the words are drawn a dot at a time
; into tiles of their own, each line at its own height.
;
; HALFWAY POINT, listed while LAUNCH BASE ENDING is ORIGINS, is the Death Egg coming down on
; Angel Island and then Mushroom Hill. The highlight is colours 9, 14 and 15 of the words'
; palette line, given what the original's highlight has.
; ===========================================================================

LS_CELLS =		35			; the tiles cover both columns
LS_ROWS =		28
LS_LEFT =		0			; first cell of each column, in those
LS_RIGHT =		19
LS_LINE_CELLS =		16
LS_ACT_CELL =		15
LS_NUMBER_CELL =	13			; MUSIC's and SOUNDS' number
LS_CHARACTER_CELL =	11			; the character's number, under ANGEL ISLAND
LS_CHARACTER_Y =	20
LS_FIRST_TILE =		$100
LS_FONT_FIRST =		$10
LS_FONT_TILES =		40
LS_NOT_LISTED =		$FF

; the lines' numbers: $20 is the original's SOUND TEST
LINE_LBZ2 =		11
LINE_BONUS =		28
LINE_MUSIC =		$20
LINE_SOUNDS =		$21
LINE_ENDING =		$22
LINE_CREDITS =		$23
LINE_HALFWAY =		$24
LINE_BONUS_3 =		$30

; DCRSDK_select_start: what the level select has started
SELECT_ENDING =		1
SELECT_CREDITS =	2			; until the credits start
SELECT_BONUS_3 =	3
SELECT_CREDITS_BLACK =	4			; and then while they are kept black
SELECT_CREDITS_DRAW =	5			; and until their first scene fades in
SELECT_KNUX_ENDING =	6			; Knuckles' own, in Sky Sanctuary
SELECT_KNUX_CREDITS =	7

LS_MUSIC_COUNT =	$33			; songs 1 to $32, then the credits
LS_FIRST_SOUND =	$33
LS_SOUND_COUNT =	$DF-LS_FIRST_SOUND	; up to $DF, less the credits

LS_Words =		RAM_start
LS_Font =		LS_Words+(LS_CELLS*LS_ROWS*$20)
LS_shown_line =		LS_Font+(LS_FONT_TILES*$20)	; word; negative for none yet
LS_shown_character =	LS_shown_line+2		; word
LS_shown_music =		LS_shown_line+4		; word
LS_shown_sound =		LS_shown_line+6		; byte
LS_no_halfway =		LS_shown_line+7		; byte: 1 if HALFWAY POINT is not listed

; line, how many acts it has as lines, how many are drawn, first cell, height with HALFWAY
; POINT listed and without it, the acts' characters and where its name is
lsline macro line,acts,drawn,cell,y,ywithout,chars,name
		dc.b line,acts,drawn,cell,y,ywithout
		dc.b chars
		even
		dc.w name-LS_Names
	endm
LSLINE_SIZE =		12

		save
		codepage LEVELSELECT
LS_Lines:
		lsline 0,2,2,LS_LEFT,4,4,"12  ",LSName_AIZ
		lsline 2,2,2,LS_LEFT,27,28,"12  ",LSName_HCZ
		lsline 4,2,2,LS_LEFT,50,52,"12  ",LSName_MGZ
		lsline 6,2,2,LS_LEFT,73,76,"12  ",LSName_CNZ
		lsline 8,2,2,LS_LEFT,96,100,"12  ",LSName_ICZ
		lsline 10,2,2,LS_LEFT,119,124,"12  ",LSName_LBZ
		lsline LINE_HALFWAY,1,1,LS_LEFT,138,LS_NOT_LISTED,"    ",LSName_Halfway
		lsline 12,2,2,LS_LEFT,157,148,"12  ",LSName_MHZ
		lsline 14,2,2,LS_LEFT,180,172,"12  ",LSName_FBZ
		lsline 16,2,2,LS_LEFT,203,196,"12  ",LSName_SOZ
		lsline 18,2,2,LS_RIGHT,4,4,"12  ",LSName_LRZ
		lsline 20,2,2,LS_RIGHT,27,28,"34  ",LSName_LRZ
		lsline 22,2,2,LS_RIGHT,50,52,"12  ",LSName_SSZ
		lsline 24,2,2,LS_RIGHT,73,76,"12  ",LSName_DEZ
		lsline 26,2,2,LS_RIGHT,96,100,"12  ",LSName_DDZ
		lsline LINE_ENDING,1,1,LS_RIGHT,119,124,"    ",LSName_Ending
		lsline LINE_CREDITS,1,1,LS_RIGHT,134,138,"    ",LSName_Credits
		lsline LINE_BONUS,2,3,LS_RIGHT,149,152,"123 ",LSName_Bonus
		lsline 30,2,2,LS_RIGHT,180,182,"12  ",LSName_Special
		lsline LINE_MUSIC,1,1,LS_RIGHT,203,204,"*   ",LSName_Music
		lsline LINE_SOUNDS,1,1,LS_RIGHT,211,212,"*   ",LSName_Sounds
LS_Lines_End:

LS_Names:
LSName_AIZ:	levselstr "ANGEL ISLAND"
LSName_HCZ:	levselstr "HYDROCITY"
LSName_MGZ:	levselstr "MARBLE GARDEN"
LSName_CNZ:	levselstr "CARNIVAL NIGHT"
LSName_ICZ:	levselstr "ICECAP"
LSName_LBZ:	levselstr "LAUNCH BASE"
LSName_Halfway:	levselstr "HALFWAY POINT"
LSName_MHZ:	levselstr "MUSHROOM HILL"
LSName_FBZ:	levselstr "FLYING BATTERY"
LSName_SOZ:	levselstr "SANDOPOLIS"
LSName_LRZ:	levselstr "LAVA REEF"
LSName_SSZ:	levselstr "SKY SANCTUARY"
LSName_DEZ:	levselstr "DEATHEGG"
LSName_DDZ:	levselstr "THE DOOMSDAY"
LSName_Ending:	levselstr "ENDING"
LSName_Credits:	levselstr "CREDITS"
LSName_Bonus:	levselstr "BONUS"
LSName_Special:	levselstr "SPECIAL STAGE"
LSName_Music:	levselstr "MUSIC       *"
LSName_Sounds:	levselstr "SOUNDS      *"
		restore

; Up and Down go through these
LS_Order:
		dc.b 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, LINE_HALFWAY, 12, 13, 14, 15, 16, 17
		dc.b 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, LINE_ENDING, LINE_CREDITS
		dc.b 28, 29, LINE_BONUS_3, 30, 31, LINE_MUSIC, LINE_SOUNDS
LS_Order_End:

; Left and Right: the line beside each of 0 to $24
LS_Across:
		dc.b 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, LINE_ENDING, LINE_CREDITS
		dc.b 28, 29, 30, 31, LINE_MUSIC, LINE_SOUNDS
		dc.b 0, 1, 2, 3, 4, 5, 6, 7, 8, 9
		dc.b 12, 13, 14, 15
		dc.b 0, 0
		dc.b 10, 11, LINE_CREDITS
		even

; =============== S U B R O U T I N E =======================================
; As the level select starts, in either edition

DCRSDK_LevelSelectOpen:
		clr.b	(DCRSDK_select_start).w
		tst.b	(DCRSDK_options+OPT_EDITION).w
		beq.s	.original
		cmpi.b	#LS_MUSIC_COUNT,(Sound_test_sound+1).w
		blo.s	.song
		clr.b	(Sound_test_sound+1).w

.song:
		cmpi.w	#LINE_HALFWAY,(Level_select_option).w	; chosen last time, and not listed now
		bne.s	.done
		tst.b	(DCRSDK_options+OPT_LBZ_ENDING).w
		bne.s	.done
		move.w	#LINE_LBZ2,(Level_select_option).w

.done:
		rts
; ---------------------------------------------------------------------------

.original:
		cmpi.w	#LINE_MUSIC,(Level_select_option).w
		bls.s	.done
		clr.w	(Level_select_option).w
		rts
; End of function DCRSDK_LevelSelectOpen

; =============== S U B R O U T I N E =======================================
; With the screen set up as the original's, and its display and interrupts off: every line,
; and the plane's cells for them

DCRSDK_LevelSelectWords:
		tst.b	(DCRSDK_options+OPT_EDITION).w
		beq.w	.done
		lea	(VDP_data_port).l,a6
		move.l	#vdpComm(tiles_to_bytes(LS_FONT_FIRST),VRAM,READ),VDP_control_port-VDP_data_port(a6)
		lea	(LS_Font).l,a1
		move.w	#bytesToLcnt(LS_FONT_TILES*$20),d0

.font:
		move.l	(a6),(a1)+
		dbf	d0,.font
		clearRAM LS_Words,(LS_CELLS*LS_ROWS*$20)
		move.w	#-1,(LS_shown_line).l
		tst.b	(DCRSDK_options+OPT_LBZ_ENDING).w
		seq	d0
		neg.b	d0
		move.b	d0,(LS_no_halfway).l

		lea	LS_Lines(pc),a3
		moveq	#0,d3

.line:
		bsr.w	LS_LineHeight
		cmpi.b	#LS_NOT_LISTED,d1
		beq.s	.notlisted
		bsr.w	LS_DrawName
		moveq	#0,d4

.act:
		bsr.w	LS_DrawAct
		addq.w	#1,d4
		cmp.b	2(a3),d4
		blo.s	.act

.notlisted:
		lea	LSLINE_SIZE(a3),a3
		cmpa.l	#LS_Lines_End,a3
		blo.s	.line

		lea	(VDP_data_port).l,a6
		move.l	#vdpComm(tiles_to_bytes(LS_FIRST_TILE),VRAM,WRITE),VDP_control_port-VDP_data_port(a6)
		lea	(LS_Words).l,a1
		move.w	#bytesToLcnt(LS_CELLS*LS_ROWS*$20),d0

.tiles:
		move.l	(a1)+,(a6)
		dbf	d0,.tiles

		move.l	#vdpComm(VRAM_Plane_A_Name_Table,VRAM,WRITE),d1
		move.w	#LS_FIRST_TILE,d2
		moveq	#LS_ROWS-1,d3

.planerow:
		move.l	d1,VDP_control_port-VDP_data_port(a6)
		moveq	#0,d0
		move.l	d0,(a6)				; the 3 cells to the left of them
		move.w	d0,(a6)
		moveq	#LS_CELLS-1,d4

.planecell:
		move.w	d2,(a6)
		addq.w	#1,d2
		dbf	d4,.planecell
		move.l	d0,(a6)				; and 2 to the right
		addi.l	#$80<<16,d1
		dbf	d3,.planerow

		lea	(Target_palette).w,a1
		lea	(Target_palette_line_4).w,a2
		move.w	1*2(a2),9*2(a1)
		move.l	6*2(a2),14*2(a1)
		jmp	(DCRSDK_CreditsReset).l
; ---------------------------------------------------------------------------

.done:
		rts
; End of function DCRSDK_LevelSelectWords

; =============== S U B R O U T I N E =======================================
; d1 = the height of the line at a3

LS_LineHeight:
		moveq	#0,d1
		move.b	4(a3),d1
		tst.b	(LS_no_halfway).l
		beq.s	.done
		move.b	5(a3),d1

.done:
		rts
; End of function LS_LineHeight

; =============== S U B R O U T I N E =======================================
; The name of the line at a3, whose height is d1, and MUSIC's or SOUNDS' number.
; d3 = highlighted or not. Trashes d0/d2/a0

LS_DrawName:
		lea	LS_Names(pc),a0
		adda.w	10(a3),a0
		moveq	#0,d0
		move.b	3(a3),d0
		moveq	#0,d5
		move.b	(a0)+,d5

.letter:
		moveq	#0,d2
		move.b	(a0)+,d2
		bsr.s	LS_DrawCell
		addq.w	#1,d0
		dbf	d5,.letter
		move.b	(Sound_test_sound+1).w,d2
		cmpi.b	#LINE_MUSIC,(a3)
		beq.s	.number
		move.b	(DCRSDK_sound_place).w,d2
		cmpi.b	#LINE_SOUNDS,(a3)
		bne.s	LS_DrawNumber.done

.number:
		moveq	#LS_RIGHT+LS_NUMBER_CELL,d0

; d2's two digits at cell d0
LS_DrawNumber:
		move.w	d2,-(sp)
		lsr.b	#4,d2
		bsr.s	.digit
		move.w	(sp)+,d2
		addq.w	#1,d0

.digit:
		andi.w	#$F,d2
		cmpi.w	#$A,d2
		blo.s	.notletter
		addq.w	#4,d2				; the font's letters come after a gap

.notletter:
		addi.w	#$10,d2
		bra.s	LS_DrawCell
; ---------------------------------------------------------------------------

.done:
		rts
; End of function LS_DrawName

; =============== S U B R O U T I N E =======================================
; Act d4's character of the line at a3

LS_DrawAct:
		moveq	#0,d2
		move.b	6(a3,d4.w),d2
		moveq	#LS_ACT_CELL,d0
		add.b	3(a3),d0
		move.w	d1,-(sp)
		move.w	d4,d5
		lsl.w	#3,d5
		add.w	d5,d1
		bsr.s	LS_DrawCell
		move.w	(sp)+,d1
		rts
; End of function LS_DrawAct

; =============== S U B R O U T I N E =======================================
; The font's tile d2, or 0 for a space, at cell d0 across and d1 dots down

LS_DrawCell:
		movem.l	d0-d2/d4-d5/a0-a1,-(sp)
		lea	LS_Blank(pc),a0
		tst.w	d2
		beq.s	.space
		lea	(LS_Font-(LS_FONT_FIRST*$20)).l,a0
		lsl.w	#5,d2
		adda.w	d2,a0

.space:
		lea	(LS_Words).l,a1
		lsl.w	#5,d0
		adda.w	d0,a1
		move.w	d1,d4
		lsr.w	#3,d4
		mulu.w	#LS_CELLS*$20,d4
		adda.w	d4,a1
		andi.w	#7,d1
		moveq	#8,d5				; dots until the tile below
		sub.w	d1,d5
		add.w	d1,d1
		add.w	d1,d1
		adda.w	d1,a1
		moveq	#8-1,d4

.dots:
		move.l	(a0)+,d0
		tst.w	d3
		beq.s	.plain
		move.l	d0,d1				; 8 added to every colour but 0
		lsr.l	#1,d1
		or.l	d0,d1
		move.l	d1,d2
		lsr.l	#2,d2
		or.l	d2,d1
		andi.l	#$11111111,d1
		lsl.l	#3,d1
		or.l	d1,d0

.plain:
		move.l	d0,(a1)+
		subq.w	#1,d5
		bne.s	.sametile
		lea	(LS_CELLS-1)*$20(a1),a1

.sametile:
		dbf	d4,.dots
		movem.l	(sp)+,d0-d2/d4-d5/a0-a1
		rts
; End of function LS_DrawCell

LS_Blank:	dc.l 0,0,0,0,0,0,0,0

; =============== S U B R O U T I N E =======================================
; Line d0, highlighted if d3 is, to its tiles, and they to video memory

LS_MarkLine:
		moveq	#0,d4				; the act
		cmpi.w	#LINE_BONUS_3,d0
		bne.s	.notbonus3
		moveq	#LINE_BONUS,d0
		moveq	#2,d4

.notbonus3:
		lea	LS_Lines(pc),a3

.find:
		move.w	d0,d1
		sub.b	(a3),d1
		cmp.b	1(a3),d1
		blo.s	.found
		lea	LSLINE_SIZE(a3),a3
		cmpa.l	#LS_Lines_End,a3
		blo.s	.find
		rts
; ---------------------------------------------------------------------------

.found:
		tst.w	d4
		bne.s	.act
		move.b	d1,d4

.act:
		bsr.w	LS_LineHeight
		bsr.w	LS_DrawName
		bsr.w	LS_DrawAct
		moveq	#0,d0
		move.b	3(a3),d0
		moveq	#0,d2
		move.b	2(a3),d2
		lsl.w	#3,d2
		moveq	#LS_LINE_CELLS,d5

; d5 cells from d0 across, of the tiles that have dots d1 to d1+d2-1
LS_Send:
		add.w	d1,d2
		subq.w	#1,d2
		lsr.w	#3,d1
		lsr.w	#3,d2
		sub.w	d1,d2
		move.w	d2,d6
		mulu.w	#LS_CELLS,d1
		add.w	d0,d1
		lsl.w	#5,d1
		lsl.w	#4,d5				; words

.row:
		move.w	d1,-(sp)
		move.w	d3,-(sp)
		move.w	d1,d2
		addi.w	#tiles_to_bytes(LS_FIRST_TILE),d2
		andi.l	#$FFFF,d1
		addi.l	#LS_Words&$FFFFFF,d1
		move.w	d5,d3
		jsr	(Add_To_DMA_Queue).l
		move.w	(sp)+,d3
		move.w	(sp)+,d1
		addi.w	#LS_CELLS*$20,d1
		dbf	d6,.row
		rts
; End of function LS_MarkLine

; =============== S U B R O U T I N E =======================================
; Every frame, with interrupts off. Z clear if A, B and C together ask to go back.

DCRSDK_LevelSelectFrame:
		move.w	(Ctrl_1).w,d0
		bsr.w	.together
		bne.w	.back
		move.w	(Ctrl_2).w,d0
		bsr.w	.together
		bne.w	.back
		bsr.w	LS_Controls

		move.w	(Level_select_option).w,d7
		cmp.w	(LS_shown_line).l,d7
		bne.s	.changed
		move.w	(Player_option).w,d0
		cmp.w	(LS_shown_character).l,d0
		bne.s	.changed
		move.w	(Sound_test_sound).w,d0
		cmp.w	(LS_shown_music).l,d0
		bne.s	.changed
		move.b	(DCRSDK_sound_place).w,d0
		cmp.b	(LS_shown_sound).l,d0
		beq.w	.done

.changed:
		move.w	(LS_shown_line).l,d0
		bmi.s	.new
		cmp.w	d7,d0
		beq.s	.new
		moveq	#0,d3
		bsr.w	LS_MarkLine

.new:
		move.w	d7,d0
		moveq	#1,d3
		bsr.w	LS_MarkLine
		cmpi.w	#LINE_MUSIC,d7			; C does not change the character there
		beq.s	.plain
		cmpi.w	#LINE_SOUNDS,d7
		bne.s	.character

.plain:
		moveq	#0,d3

.character:
		moveq	#LS_CHARACTER_CELL,d0
		moveq	#LS_CHARACTER_Y,d1
		move.w	(Player_option).w,d2
		bsr.w	LS_DrawNumber
		moveq	#LS_CHARACTER_CELL,d0
		moveq	#8,d2
		moveq	#2,d5
		bsr.w	LS_Send
		move.w	d7,(LS_shown_line).l
		move.w	(Player_option).w,(LS_shown_character).l
		move.w	(Sound_test_sound).w,(LS_shown_music).l
		move.b	(DCRSDK_sound_place).w,(LS_shown_sound).l

.done:
		moveq	#0,d0
		rts
; ---------------------------------------------------------------------------

.back:
		jsr	(DCRSDK_CreditsReset).l
		moveq	#signextendB(sfx_EnterSS),d0
		jsr	(Play_SFX).l
		moveq	#signextendB(cmd_FadeOut),d0
		jsr	(Play_Music).l
		jsr	(Pal_FadeToBlack).l
		move.b	#GameMode_TitleScreen,(Game_mode).w	; Title_screen_option still says SOUND TEST
		moveq	#1,d0
		rts
; ---------------------------------------------------------------------------
; Z clear if all three are held, and one of them was pressed this frame

.together:
		move.w	d0,d1
		andi.w	#button_A_mask|button_B_mask|button_C_mask,d1
		beq.s	.no
		lsr.w	#8,d0
		andi.w	#button_A_mask|button_B_mask|button_C_mask,d0
		cmpi.w	#button_A_mask|button_B_mask|button_C_mask,d0
		bne.s	.not
		moveq	#1,d0

.no:
		rts
; ---------------------------------------------------------------------------

.not:
		moveq	#0,d0
		rts
; End of function DCRSDK_LevelSelectFrame

; =============== S U B R O U T I N E =======================================

LS_Controls:
		moveq	#button_up_mask|button_down_mask,d1
		and.b	(Ctrl_1_pressed).w,d1
		bne.s	.repeat
		subq.w	#1,(Level_select_repeat).w
		bpl.s	.notmoved

.repeat:
		move.w	#$B,(Level_select_repeat).w
		moveq	#button_up_mask|button_down_mask,d1
		and.b	(Ctrl_1).w,d1
		beq.s	.notmoved
		moveq	#1,d2
		btst	#button_up,d1
		beq.s	.down
		moveq	#-1,d2

.down:
		move.w	(Level_select_option).w,d0
		lea	LS_Order(pc),a0
		moveq	#0,d1

.find:
		cmp.b	(a0,d1.w),d0
		beq.s	.step
		addq.w	#1,d1
		cmpi.w	#LS_Order_End-LS_Order,d1
		blo.s	.find
		moveq	#0,d1

.step:
		add.w	d2,d1
		bpl.s	.notfirst
		moveq	#LS_Order_End-LS_Order-1,d1

.notfirst:
		cmpi.w	#LS_Order_End-LS_Order,d1
		blo.s	.notlast
		moveq	#0,d1

.notlast:
		moveq	#0,d0
		move.b	(a0,d1.w),d0
		cmpi.w	#LINE_HALFWAY,d0
		bne.s	.listed
		tst.b	(LS_no_halfway).l
		bne.s	.step

.listed:
		move.w	d0,(Level_select_option).w
		rts
; ---------------------------------------------------------------------------

.notmoved:
		move.b	(Ctrl_1_pressed).w,d1
		move.w	(Level_select_option).w,d0
		cmpi.w	#LINE_MUSIC,d0
		beq.s	.music
		cmpi.w	#LINE_SOUNDS,d0
		beq.s	.sounds
		moveq	#button_left_mask|button_right_mask,d2
		and.b	d1,d2
		beq.s	.notacross
		cmpi.w	#LINE_BONUS_3,d0
		bne.s	.notbonus3
		moveq	#LINE_BONUS+1,d0

.notbonus3:
		lea	LS_Across(pc),a0
		move.b	(a0,d0.w),d0
		move.w	d0,(Level_select_option).w

.notacross:
		btst	#button_C,d1
		beq.s	.done
		move.w	(Player_option).w,d0
		jsr	(DCRSDK_LevelSelectNext).l
		move.w	d0,(Player_option).w

.done:
		rts
; ---------------------------------------------------------------------------
; Each number is the place in its list, from 0. d2 = how many there are

.music:
		lea	(Sound_test_sound+1).w,a0
		moveq	#LS_MUSIC_COUNT,d2
		bsr.s	.number
		addq.w	#1,d0				; the first song is 1
		cmpi.w	#LS_MUSIC_COUNT,d0
		blo.s	.play
		move.w	#mus_CreditsK&$FF,d0
		bra.s	.play
; ---------------------------------------------------------------------------

.sounds:
		lea	(DCRSDK_sound_place).w,a0
		move.w	#LS_SOUND_COUNT,d2
		bsr.s	.number
		addi.w	#LS_FIRST_SOUND,d0
		cmpi.w	#mus_CreditsK&$FF,d0
		blo.s	.play
		addq.w	#1,d0				; it is with the songs

.play:
		btst	#button_C,d1
		beq.s	.notplay
		move.w	d1,-(sp)
		move.w	d0,-(sp)
		jsr	(Play_Music).l
		move.w	(sp)+,d0
		bsr.s	LS_SoundCodes
		move.w	(sp)+,d1

.notplay:
		btst	#button_B,d1
		beq.s	.done
		moveq	#signextendB(cmd_Stop),d0
		jmp	(Play_Music).l
; ---------------------------------------------------------------------------

.number:
		moveq	#0,d0
		move.b	(a0),d0
		btst	#button_left,d1
		beq.s	.notleft
		subq.w	#1,d0
		bpl.s	.notleft
		add.w	d2,d0

.notleft:
		btst	#button_right,d1
		beq.s	.notright
		addq.w	#1,d0

.notright:
		btst	#button_A,d1
		beq.s	.notsixteen
		addi.w	#$10,d0

.notsixteen:
		cmp.w	d2,d0
		blo.s	.inlist
		sub.w	d2,d0

.inlist:
		move.b	d0,(a0)
		rts
; End of function LS_Controls

; =============== S U B R O U T I N E =======================================
; Sonic 3's sound test codes. d0 = the sound that was just played

LS_SoundCodes:
		lea	LS_Codes(pc),a1
		lea	(Level_select_cheat_counter).w,a0
		moveq	#4-1,d3

.code:
		moveq	#0,d1
		move.b	(a0),d1
		cmp.b	(a1,d1.w),d0
		beq.s	.right
		clr.b	(a0)
		bra.s	.next
; ---------------------------------------------------------------------------

.right:
		addq.b	#1,(a0)
		cmpi.b	#4,(a0)
		blo.s	.next
		clr.b	(a0)
		movem.l	d0/d3/a0-a1,-(sp)
		add.w	d3,d3
		move.w	.done(pc,d3.w),d3
		jsr	.done(pc,d3.w)
		movem.l	(sp)+,d0/d3/a0-a1

.next:
		addq.w	#1,a0
		addq.w	#4,a1
		dbf	d3,.code
		rts
; ---------------------------------------------------------------------------
.done:
		dc.w .emeralds-.done, .continues-.done, .debug-.done, .select-.done
; ---------------------------------------------------------------------------

.select:
		move.w	#$101,(Level_select_flag).w
		bra.s	.ring
; ---------------------------------------------------------------------------

.debug:
		move.w	#$101,(Debug_cheat_flag).w

.ring:
		moveq	#signextendB(sfx_RingRight),d0
		jmp	(Play_SFX).l
; ---------------------------------------------------------------------------

.continues:
		move.b	#15,(Continue_count).w
		moveq	#signextendB(mus_Continue),d0
		jmp	(Play_Music).l
; ---------------------------------------------------------------------------

.emeralds:
		move.b	#7,(Chaos_emerald_count).w
		moveq	#signextendB(mus_Emerald),d0
		jmp	(Play_Music).l
; End of function LS_SoundCodes

; ---------------------------------------------------------------------------
; as Level_select_cheat_counter and Debug_mode_cheat_counter have their places in them
LS_Codes:
		dc.b $19, $65, 9, $17			; level select
		dc.b 1, 3, 5, 7				; debug mode
		dc.b 1, 1, 2, 4				; 15 continues
		dc.b 2, 4, 5, 6				; the Chaos Emeralds

; =============== S U B R O U T I N E =======================================
; Start: d0 = the zone and act of one of the lines added, SELECT_LEAVE for SOUNDS, -1 to
; refuse, or 0 for a line of the original's

SELECT_LEAVE =		$7FFF

DCRSDK_LevelSelectZone:
		move.w	(Level_select_option).w,d1
		cmpi.w	#LINE_CREDITS,d1
		beq.s	.credits
		cmpi.w	#LINE_ENDING,d1
		beq.s	.ending
		jsr	(DCRSDK_CreditsReset).l
		move.w	(Level_select_option).w,d1
		cmpi.w	#LINE_SOUNDS,d1
		blo.w	.original
		beq.s	.leave
		cmpi.w	#LINE_HALFWAY,d1
		beq.s	.halfway
		bra.s	.bonus3
; ---------------------------------------------------------------------------

.ending:
		cmpi.w	#3,(Player_mode).w
		beq.s	.knuckles
		move.b	#SELECT_ENDING,(DCRSDK_select_start).w
		move.w	#$D01,d0
		rts
; ---------------------------------------------------------------------------

.knucklescredits:
		move.b	#SELECT_KNUX_CREDITS,(DCRSDK_select_start).w
		move.w	#$A01,d0
		rts
; ---------------------------------------------------------------------------

.knuckles:
		move.b	#SELECT_KNUX_ENDING,(DCRSDK_select_start).w
		move.w	#$A01,d0
		rts
; ---------------------------------------------------------------------------

.credits:
		cmpi.w	#3,(Player_mode).w
		beq.s	.knucklescredits
		move.b	#SELECT_CREDITS,(DCRSDK_select_start).w
		move.w	#$D01,d0
		rts
; ---------------------------------------------------------------------------

.halfway:
		cmpi.w	#3,(Player_mode).w		; Knuckles never sees it
		beq.s	.refuse
		move.b	#KEEP_MUSIC_DEATH_EGG,(DCRSDK_keep_music).w
		move.w	#$700,d0
		rts
; ---------------------------------------------------------------------------

.bonus3:
		tst.w	(SK_alone_flag).w		; its art is in Sonic 3's half
		bne.s	.refuse
		move.b	#SELECT_BONUS_3,(DCRSDK_select_start).w
		move.w	#$1300,d0
		rts
; ---------------------------------------------------------------------------

.refuse:
		moveq	#-1,d0
		rts
; ---------------------------------------------------------------------------

.leave:
		move.w	#SELECT_LEAVE,d0
		rts
; ---------------------------------------------------------------------------

.original:
		moveq	#0,d0
		rts
; End of function DCRSDK_LevelSelectZone

; =============== S U B R O U T I N E =======================================
; With a level's own art queued: what an earlier level would have left in video memory

DCRSDK_LevelSelectArt:
		cmpi.b	#SELECT_BONUS_3,(DCRSDK_select_start).w
		beq.s	.bonus3
		rts
; ---------------------------------------------------------------------------

.bonus3:
		clr.b	(DCRSDK_select_start).w
		lea	(PLC_SpikesSprings).l,a1
		jmp	(Load_PLC_Raw).l
; End of function DCRSDK_LevelSelectArt

; =============== S U B R O U T I N E =======================================
; Before Ending_ScreenEvent. CREDITS starts at the fade into the plane scene, set up as
; loc_5AB96 does: the background as the fall leaves it, and black while the fade runs

DCRSDK_CreditsOnly:
		cmpi.b	#SELECT_CREDITS_BLACK,(DCRSDK_select_start).w
		beq.w	.isblack
		cmpi.b	#SELECT_CREDITS_DRAW,(DCRSDK_select_start).w
		beq.w	.isdrawn
		cmpi.b	#SELECT_CREDITS,(DCRSDK_select_start).w
		bne.w	.done
		movem.l	d7-a6,-(sp)
		move.b	#SELECT_CREDITS_BLACK,(DCRSDK_select_start).w
		lea	(Pal_Ending1).l,a1
		lea	(Normal_palette_line_2).w,a5
		moveq	#bytesToLcnt($60),d0

.palette:
		move.l	(a1)+,(a5)+
		dbf	d0,.palette
		jsr	(sub_5B116).l
		clr.w	(Events_fg_5).w
		move.w	#4,(Events_routine_bg).w
		move.w	#$618,(_unkEE98).w
		move.w	#$2E0,(_unkEE9C).w
		move.w	#$2E0,(Camera_Y_pos_BG_rounded).w
		move.w	#$4F8,(Events_bg+$00).w
		move.w	#$2B4,(Events_bg+$02).w
		jsr	(sub_5B0A8).l
		jsr	(Reset_TileOffsetPositionEff).l
		clr.w	(Events_fg_4).w
		move.w	#$40-1,(Palette_fade_info).w
		move.w	#$15,(Events_bg+$08).w
		tst.b	(Kos_modules_left).w
		bne.s	.loading
		clr.w	(Events_bg+$08).w		; no fade to wait for

.loading:
		st	(Palette_fade_timer).w
		st	(Palette_cycle_counters+$00).w
		move.w	#$C,(Events_routine_fg).w
		tst.b	(Super_Sonic_Knux_flag).w
		bne.s	.super
		tst.b	(Super_Tails_flag).w
		beq.s	.notsuper

.super:
		clr.b	(Super_palette_status).w
		clr.w	(Palette_frame).w
		clr.b	(Super_Sonic_Knux_flag).w
		clr.b	(Super_Tails_flag).w
		cmpi.w	#3,(Player_mode).w
		beq.s	.notsuper
		move.l	#Map_Sonic,(Player_1+mappings).w
		cmpi.w	#2,(Player_mode).w
		bne.s	.notsuper
		move.l	#Map_Tails,(Player_1+mappings).w

.notsuper:
		movem.l	(sp)+,d7-a6
		bra.s	.black
; ---------------------------------------------------------------------------

.isblack:
		cmpi.w	#$C,(Events_routine_fg).w
		beq.s	.black
		move.b	#SELECT_CREDITS_DRAW,(DCRSDK_select_start).w
		cmpi.b	#7,(Super_emerald_count).w
		blo.s	.done
		move.b	#5,(Player_1+anim).w		; out of sight, where the fall leaves him
		clr.b	(Player_1+mapping_frame).w
		move.b	#$83,(Player_1+object_control).w
		move.l	#$5F<<16,(Player_1+x_pos).w
		move.l	#$104<<16,(Player_1+y_pos).w
		clr.l	(Player_1+x_vel).w
		clr.w	(Player_1+ground_vel).w
		rts
; ---------------------------------------------------------------------------

.isdrawn:
		cmpi.w	#$1C,(Events_routine_fg).w
		beq.s	.over
		cmpi.w	#$34,(Events_routine_fg).w
		blo.s	.done

.over:
		clr.b	(DCRSDK_select_start).w
		rts
; ---------------------------------------------------------------------------

.black:
		movem.l	d0/a1,-(sp)
		lea	(Normal_palette).w,a1
		moveq	#bytesToLcnt($80),d0

.clear:
		clr.l	(a1)+
		dbf	d0,.clear
		movem.l	(sp)+,d0/a1

.done:
		rts
; End of function DCRSDK_CreditsOnly

; =============== S U B R O U T I N E =======================================
; After ScreenEvents. The first scene is drawn two rows a frame, behind black. Z clear if
; it is still being drawn, after sending what there is to its planes, to go on at once.

DCRSDK_CreditsNow:
		cmpi.b	#SELECT_KNUX_ENDING,(DCRSDK_select_start).w
		beq.w	.started
		bhi.s	.knuckles
		cmpi.b	#SELECT_CREDITS_BLACK,(DCRSDK_select_start).w
		beq.s	.draw
		cmpi.b	#SELECT_CREDITS_DRAW,(DCRSDK_select_start).w
		bne.s	.ready
		cmpi.w	#$1C,(Events_routine_fg).w	; Knuckles' scene fades in
		beq.s	.ready
		cmpi.w	#$34,(Events_routine_fg).w	; the plane's does
		bhs.s	.ready

.draw:
		move	#$2700,sr
		movem.l	d0-a6,-(sp)
		jsr	(VInt_DrawLevel).l
		movem.l	(sp)+,d0-a6
		move	#$2300,sr
		moveq	#1,d0
		rts
; ---------------------------------------------------------------------------

.ready:
		moveq	#0,d0
		rts
; ---------------------------------------------------------------------------

.knuckles:
		st	(Palette_cycle_counters).w	; no colours change until the scene has faded in
		cmpi.w	#$10,(Events_routine_fg).w	; the credits
		bhs.s	.drawn
		cmpi.w	#8,(Events_routine_fg).w
		bne.s	.draw
		st	(Events_fg_4+1).w		; the island has gone by
		bra.s	.draw
; ---------------------------------------------------------------------------

.drawn:
		tst.w	(Palette_fade_timer).w
		bne.s	.ready
		clr.b	(Palette_cycle_counters).w

.started:
		clr.b	(DCRSDK_select_start).w
		bra.s	.ready
; End of function DCRSDK_CreditsNow

; =============== S U B R O U T I N E =======================================
; Sky Sanctuary's second act as it is when Mecha Sonic has been beaten and the screen is
; white: Knuckles' ending, from the level select. For CREDITS, as his ending leaves it.

DCRSDK_KnucklesEnding:
		movem.l	d7-a0/a2-a3,-(sp)
		bsr.s	.setup
		movem.l	(sp)+,d7-a0/a2-a3
		rts
; ---------------------------------------------------------------------------

.setup:
		move.w	#$240,d0
		move.w	d0,(Camera_X_pos).w
		move.w	d0,(Camera_X_pos_copy).w
		move.w	d0,(Camera_min_X_pos).w
		move.w	d0,(Camera_max_X_pos).w
		move.w	#$400,d0
		move.w	d0,(Camera_Y_pos).w
		move.w	d0,(Camera_Y_pos_copy).w
		move.w	d0,(Camera_min_Y_pos).w
		move.w	d0,(Camera_max_Y_pos).w
		move.w	d0,(Camera_target_max_Y_pos).w
		st	(Scroll_lock).w
		st	(Events_fg_4+1).w		; the ground goes
		st	(_unkFAA2).w
		cmpi.b	#SELECT_KNUX_CREDITS,(DCRSDK_select_start).w
		beq.s	.credits
		jsr	(DCRSDK_EndingPicked).l
		lea	(Pal_Knuckles).l,a1
		lea	(Target_palette).w,a2
		moveq	#$20/4-1,d0

.knuckles:
		move.l	(a1)+,(a2)+
		dbf	d0,.knuckles
		jsr	(AllocateObject).l
		bne.s	.done
		move.l	#loc_5E6C0,(a1)			; the scene
		jsr	(CreateNewSprite4).l
		bne.s	.done
		move.l	#loc_59078,(a1)			; the camera
		move.w	#1,$30(a1)
		jsr	(CreateNewSprite4).l
		bne.s	.done
		move.l	#loc_85EE6,(a1)			; the fade from white

.done:
		rts
; ---------------------------------------------------------------------------

.credits:
		jsr	(sub_5FE82).l			; how many emeralds there are
		move.w	#4,(Events_routine_fg).w
		move.b	#$3F,(_unkFAB9).w		; the clouds
		move.w	#$2A0,(Camera_Y_pos).w
		move.w	#$80,(_unkFAC4).w
		tst.b	(_unkFA88).w
		bpl.s	.island
		move.w	#$600,(Camera_Y_pos).w
		neg.w	(_unkFAC4).w
		jsr	(AllocateObject).l
		bne.s	.island
		move.l	#loc_59078,(a1)			; it falls after the credits
		move.b	#8,routine(a1)
		move.w	#$2000,$30(a1)
		st	$38(a1)
		st	$39(a1)
		move.w	#$8000,$3C(a1)

.island:
		move.w	(Camera_Y_pos).w,(Camera_Y_pos_copy).w
		jsr	(AllocateObject).l
		bne.s	.colours
		move.l	#loc_5F94C,(a1)

.colours:
		lea	(Pal_FBZCloud).l,a1
		lea	(Target_palette).w,a2
		moveq	#$10/4-1,d0

.cloud:
		move.l	(a1)+,(a2)+
		dbf	d0,.cloud
		lea	(Pal_EndingSmallPlane).l,a1
		lea	(Target_palette_line_2).w,a2
		moveq	#$20/4-1,d0

.plane:
		move.l	(a1)+,(a2)+
		dbf	d0,.plane
		move.w	#$EE,(Target_palette_line_2+2).w
		tst.b	(_unkFA88).w
		ble.s	.notsuper
		move.l	#$8C00CE0,(Target_palette_line_3+$1C).w

.notsuper:
		rts
; End of function DCRSDK_KnucklesEnding

; =============== S U B R O U T I N E =======================================
; Where the island is as those credits start

DCRSDK_KnucklesIsland:
		clr.l	(_unkEE9C).w
		cmpi.b	#SELECT_KNUX_CREDITS,(DCRSDK_select_start).w
		bne.s	.done
		move.l	#$2180E15,(_unkEE9C).w
		tst.b	(_unkFA88).w
		bmi.s	.done
		move.l	#$FEB88E15,(_unkEE9C).w

.done:
		rts
; End of function DCRSDK_KnucklesIsland
