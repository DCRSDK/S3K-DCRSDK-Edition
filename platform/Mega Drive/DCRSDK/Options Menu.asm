; ===========================================================================
; DCRSDK Edition: the options screen (GameMode_OptionsMenu, $24)
;
; 68000 version of src/dcrsdk_options_menu.c. Reached from OPTIONS on the title
; menu. It uses the level select's background, font and palette, with Sonic 3's
; credits music.
;
; Left/Right turn the page and Up/Down choose a line, scrolling a long page. A and
; C change it forwards and backwards, or A opens the page of a line such as LEVELS.
; B or Start goes back to the parent page, or saves the options and returns to the
; title.
;
; What the pages hold is in 'DCRSDK/Options Data.asm'.
; Lines whose feature is not in the game yet are drawn grey and say so in the
; ticker. Their settings can still be changed and are saved.
; ===========================================================================

OM_TITLE_ROW =		1
OM_BODY_ROW =		3
OM_BODY_ROWS =		20
OM_FOOTER_ROW =		24
OM_TICKER_ROW =		26
OM_BAND_ROW =		25	; the ticker is on a dark band of sprites, 3 rows high
OM_BAND_TILE =		$80	; 12 solid tiles
OM_ARROW_COLUMN =	38
OM_HEADING_COLUMN =	2
OM_LABEL_COLUMN =	4
OM_VALUE_COLUMN =	27
OM_VALUE_WIDTH =	11
OM_SCREEN_COLUMNS =	40
OM_PLANE_COLUMNS =	64
OM_TICKER_DELAY =	90	; frames before a new text starts to move
OM_TICKER_GAP =		12	; blank columns between texts
OM_TICKER_MAX =		$280
OM_MOST_LINES =		$80

; The screen's variables are in the chunk table, which nothing else uses here.
OM_page =		ramaddr($FF4000)	; word
OM_selected =		OM_page+2		; word ; index in OM_lines
OM_line_count =		OM_page+4		; word
OM_parent_selected =	OM_page+6		; word ; the line that opened the current sub-page
OM_ticker_length =	OM_page+8		; word
OM_ticker_read =	OM_page+$A		; word ; next character to write
OM_ticker_pixel =	OM_page+$C		; word ; distance scrolled
OM_ticker_wait =	OM_page+$E		; word
OM_scroll =		OM_page+$100		; word ; the first row shown of a long page
OM_lines =		OM_page+$500		; OM_MOST_LINES longs ; the records of the page's lines
OM_ticker_text =	OM_page+$110		; OM_TICKER_MAX bytes

; ---------------------------------------------------------------------------

DCRSDK_OptionsMenu:
		jsr	(Pal_FadeToBlack).l
		bsr.w	OM_SetUpScreen
		bra.w	OM_Start

; =============== S U B R O U T I N E =======================================
; The level select's background and font, and the ticker's band. The edition
; selector uses it too. Leaves interrupts and the display off.

OM_SetUpScreen:
		move	#$2700,sr
		move.w	(VDP_reg_1_command).w,d0
		andi.b	#$BF,d0
		move.w	d0,(VDP_control_port).l		; display off
		jsr	(Clear_DisplayData).l
		jsr	(Clear_Nem_Queue).l		; drop any art the title still had queued
		lea	(VDP_control_port).l,a6
		move.w	#$8004,(a6)
		move.w	#$8230,(a6)			; plane A at $C000
		move.w	#$8407,(a6)			; plane B at $E000
		move.w	#$8700,(a6)
		move.w	#$8C81,(a6)
		move.w	#$9001,(a6)			; 64x32 planes
		move.w	#$8B03,(a6)			; a horizontal scroll value for each line, for the ticker
		jsr	(Init_SpriteTable).l
		clearRAM	Sprite_table_input,(Sprite_table_input_end-Sprite_table_input)
		clearRAM	Object_RAM,(Kos_decomp_buffer-Object_RAM)
		clr.w	(DMA_queue).w
		move.l	#DMA_queue,(DMA_queue_slot).w

		; font, then the punctuation it lacks
		move.l	#vdpComm(tiles_to_bytes($010),VRAM,WRITE),(VDP_control_port).l
		lea	(ArtNem_S22POptions).l,a0
		jsr	(Nem_Decomp).l
		move.l	#vdpComm(tiles_to_bytes(OM_GLYPH_TILE),VRAM,WRITE),(VDP_control_port).l
		lea	OM_Glyphs(pc),a0
		lea	(VDP_data_port).l,a5
		move.w	#bytesToLcnt(OM_Glyphs_End-OM_Glyphs),d0

.glyphs:
		move.l	(a0)+,(a5)
		dbf	d0,.glyphs

		; the ticker's band
		move.l	#vdpComm(tiles_to_bytes(OM_BAND_TILE),VRAM,WRITE),(VDP_control_port).l
		move.l	#$11111111,d1
		moveq	#bytesToLcnt(tiles_to_bytes(4*3)),d0

.bandart:
		move.l	d1,(a5)
		dbf	d0,.bandart
		lea	(Sprite_table).w,a1
		moveq	#1,d1				; link, then x position
		move.w	#$80,d2
		moveq	#OM_SCREEN_COLUMNS/4-1,d0

.band:
		move.w	#$80+(OM_BAND_ROW*8),(a1)+
		move.b	#$E,(a1)+			; 4x3 tiles
		move.b	d1,(a1)+
		move.w	#make_art_tile(OM_BAND_TILE,2,0),(a1)+
		move.w	d2,(a1)+
		addq.w	#1,d1
		addi.w	#$20,d2
		dbf	d0,.band
		clr.b	-5(a1)				; the last one

		; background
		lea	(RAM_start).l,a1
		lea	(MapEni_S22POptions).l,a0
		move.w	#make_art_tile($000,3,0),d0
		jsr	(Eni_Decomp).l
		lea	(RAM_start).l,a1
		move.l	#vdpComm(VRAM_Plane_B_Name_Table,VRAM,WRITE),d0
		moveq	#40-1,d1
		moveq	#28-1,d2
		jsr	(Plane_Map_To_VRAM).l
		clr.w	(Anim_Counters).w
		lea	(AniPLC_SONICMILES).l,a2
		jsr	(AnimateTiles_DoAniPLC).l

		moveq	#PalID_S2Menu,d0
		jmp	(LoadPalette).l
; End of function OM_SetUpScreen

; ---------------------------------------------------------------------------

OM_Start:
		bsr.w	DCRSDK_OptionsLoadCodes
		move.w	#$AAA,(Target_palette_line_2+$C).w	; line 1's text colour: not in the game yet
		move.w	#$610,(Target_palette_line_3+2).w	; the band, the background's blue at half brightness

		clr.w	(OM_page).l
		moveq	#0,d0
		bsr.w	OM_OpenPage

		moveq	#signextendB(mus_Credits3),d0
		jsr	(Play_Music).l
		move.b	#VInt_ID_16,(V_int_routine).w
		jsr	(Wait_VSync).l
		move.w	(VDP_reg_1_command).w,d0
		ori.b	#$40,d0
		move.w	d0,(VDP_control_port).l		; display on
		jsr	(Pal_FadeFromBlack).l

OM_MainLoop:
		move.b	#VInt_ID_16,(V_int_routine).w
		jsr	(Wait_VSync).l
		lea	(AniPLC_SONICMILES).l,a2
		jsr	(AnimateTiles_DoAniPLC).l
		bsr.w	OM_MoveTicker

		move.b	(Ctrl_1_pressed).w,d0
		or.b	(Ctrl_2_pressed).w,d0
		beq.s	OM_MainLoop
		move.b	d0,d1
		andi.b	#button_B_mask|button_start_mask,d1
		bne.w	OM_Back
		move.b	(Ctrl_1_held).w,d1
		or.b	(Ctrl_2_held).w,d1
		btst	#button_C,d1
		beq.s	.noskip
		move.b	d0,d1
		andi.b	#button_up_mask|button_down_mask,d1
		bne.w	OM_SkipLines

.noskip:
		btst	#button_A,d0
		bne.s	OM_PressedA
		btst	#button_C,d0
		bne.w	OM_ChangeValue
		move.b	d0,d1
		andi.b	#button_up_mask|button_down_mask,d1
		bne.w	OM_MoveSelection
		btst	#button_left,d0
		bne.s	OM_PreviousPage
		btst	#button_right,d0
		bne.s	OM_NextPage
		bra.s	OM_MainLoop
; ---------------------------------------------------------------------------

OM_PressedA:
		bsr.w	OM_GetSelected
		cmpi.b	#OM_KIND_SUBPAGE,OM_RECORD_KIND(a0)
		bne.w	OM_ChangeValue
		move.w	(OM_selected).l,(OM_parent_selected).l
		moveq	#0,d0
		move.b	OM_RECORD_OPTION(a0),d0		; for these lines, the page to open
		move.w	d0,(OM_page).l
		moveq	#0,d0
		bsr.w	OM_OpenPage
		bra.w	OM_MainLoop

; The main pages come first in OM_Pages. CHEATS, the last, is left out while it is locked.
OM_PreviousPage:
		moveq	#-1,d1
		bra.s	OM_TurnPage

OM_NextPage:
		moveq	#1,d1

OM_TurnPage:
		move.w	(OM_page).l,d0
		cmpi.w	#OM_PAGE_CODES,d0		; the codes pages turn among themselves
		blo.s	.notcodes
		add.w	d1,d0
		cmpi.w	#OM_PAGE_CODES,d0
		bhs.s	.codesnotbelow
		moveq	#OM_PAGE_CODES+OM_CODE_PAGES-1,d0

.codesnotbelow:
		cmpi.w	#OM_PAGE_CODES+OM_CODE_PAGES,d0
		blo.s	.notabove
		moveq	#OM_PAGE_CODES,d0
		bra.s	.notabove

.notcodes:
		cmpi.w	#OM_MAIN_PAGES,d0
		bhs.w	OM_MainLoop			; sub-pages have no neighbours
		bsr.w	OM_CountMainPages		; d2 = pages shown
		add.w	d1,d0
		bpl.s	.notbelow
		move.w	d2,d0
		subq.w	#1,d0

.notbelow:
		cmp.w	d2,d0
		blo.s	.notabove
		moveq	#0,d0

.notabove:
		move.w	d0,(OM_page).l
		moveq	#0,d0
		bsr.w	OM_OpenPage
		bra.w	OM_MainLoop
; ---------------------------------------------------------------------------

OM_Back:
		move.w	(OM_page).l,d0
		cmpi.w	#OM_MAIN_PAGES,d0
		blo.s	OM_Exit
		bsr.w	OM_GetPage
		move.w	OM_PAGE_PARENT(a1),(OM_page).l
		move.w	(OM_parent_selected).l,d0
		bsr.w	OM_OpenPage
		bra.w	OM_MainLoop

OM_Exit:
		jsr	(DCRSDK_SaveOptions).l
		bsr.w	DCRSDK_SaveCodes
		moveq	#signextendB(sfx_EnterSS),d0
		jsr	(Play_SFX).l
		move.b	#GameMode_TitleScreen,(Game_mode).w	; Title_screen_option still says OPTIONS
		rts
; ---------------------------------------------------------------------------

OM_SkipLines:
		cmpi.w	#OM_PAGE_CODES,(OM_page).l	; C held: a group at a time
		blo.s	OM_MoveSelection
		cmpi.w	#OM_PAGE_MY_CODES,(OM_page).l
		beq.s	OM_MoveSelection
		moveq	#1,d1
		btst	#button_up,d0
		beq.s	.step
		moveq	#-1,d1

.step:
		move.w	(OM_selected).l,d0
		move.w	d0,d6
		bsr.w	OM_SkipGroup
		bra.s	OM_Select

OM_MoveSelection:
		moveq	#1,d1
		btst	#button_up,d0
		beq.s	.step
		moveq	#-1,d1

.step:
		move.w	(OM_selected).l,d0
		move.w	d0,d6
		bsr.w	OM_FindLine

OM_Select:
		cmp.w	d0,d6
		beq.w	OM_MainLoop
		move.w	d0,(OM_selected).l
		move	#$2700,sr
		bsr.w	OM_ScrollToSelected
		beq.s	.scrolled
		bsr.w	OM_DrawBody
		bra.s	.ticker

.scrolled:
		move.w	d0,-(sp)
		move.w	d6,d0
		bsr.w	OM_DrawLine			; the old line, in its own colour again
		move.w	(sp)+,d0
		bsr.w	OM_DrawLine

.ticker:
		bsr.w	OM_StartTicker
		move	#$2300,sr
		bra.w	OM_MainLoop
; ---------------------------------------------------------------------------

OM_ChangeValue:
		move.b	d0,d2
		bsr.w	OM_GetSelected
		cmpi.b	#OM_KIND_CODE,OM_RECORD_KIND(a0)
		beq.w	OM_ChangeCode
		cmpi.b	#OM_KIND_MYCODE,OM_RECORD_KIND(a0)
		beq.w	OM_ChangeMyCode
		cmpi.b	#OM_KIND_OPTION,OM_RECORD_KIND(a0)
		bne.w	OM_MainLoop
		moveq	#0,d0
		move.b	OM_RECORD_OPTION(a0),d0
		lea	(DCRSDK_options).w,a2
		adda.w	d0,a2				; a2 = the setting
		bsr.w	DCRSDK_GetOptionInfo		; a1 = its values
		move.b	(a2),d1
		btst	#button_A,d2
		bne.s	.forward
		subq.b	#1,d1
		bcc.s	.store
		move.b	(a1),d1
		subq.b	#1,d1
		bra.s	.store

.forward:
		addq.b	#1,d1
		cmp.b	(a1),d1
		blo.s	.store
		moveq	#0,d1

.store:
		move.b	d1,(a2)
		bsr.w	DCRSDK_OptionChanged
		moveq	#signextendB(sfx_Switch),d0
		jsr	(Play_SFX).l
		move.w	(OM_selected).l,d0
		move	#$2700,sr
		bsr.w	OM_DrawLine
		move	#$2300,sr
		bra.w	OM_MainLoop

; A code: only A changes it, as C with Up or Down skips a group
OM_ChangeCode:
		btst	#button_A,d2
		beq.w	OM_MainLoop
		moveq	#0,d0
		move.b	OM_RECORD_OPTION(a0),d0
		bsr.w	DCRSDK_StepCode
		bra.s	OM_CodeChanged

OM_ChangeMyCode:
		btst	#button_A,d2
		beq.w	OM_EditMyCode
		moveq	#0,d0
		move.b	OM_RECORD_OPTION(a0),d0
		bsr.w	OM_SwitchMyCode

OM_CodeChanged:
		moveq	#signextendB(sfx_Switch),d0
		jsr	(Play_SFX).l
		move	#$2700,sr
		move.w	(OM_selected).l,d0
		bsr.w	OM_DrawLine
		bsr.w	OM_GetSelected
		cmpi.b	#CODE_CHOICE,OM_RECORD_OPTION(a0)
		blo.s	.same
		bsr.w	OM_StartTicker			; the ticker shows the code as chosen

.same:
		move	#$2300,sr
		bra.w	OM_MainLoop

; =============== S U B R O U T I N E =======================================
; Shows OM_page, with the line in d0 chosen, or the first one after it that can be.

OM_OpenPage:
		move	#$2700,sr
		move.w	d0,-(sp)

		; list the page's lines
		move.w	(OM_page).l,d0
		bsr.w	OM_GetPage
		movea.l	OM_PAGE_LINES(a1),a0
		lea	(OM_lines).l,a2
		moveq	#0,d1

.list:
		cmpi.b	#OM_KIND_END,OM_RECORD_KIND(a0)
		beq.s	.listed
		move.l	a0,(a2)+
		addq.w	#1,d1
		addq.w	#OM_RECORD_LABEL,a0

.skiplabel:
		tst.b	(a0)+
		bpl.s	.skiplabel

.skiptext:
		tst.b	(a0)+
		bpl.s	.skiptext
		move.w	a0,d0
		andi.w	#1,d0
		adda.w	d0,a0				; records start at even addresses
		bra.s	.list

.listed:
		move.w	d1,(OM_line_count).l

		; clear plane A, the ticker's row too
		lea	(VDP_data_port).l,a5
		move.l	#vdpComm(VRAM_Plane_A_Name_Table,VRAM,WRITE),(VDP_control_port).l
		moveq	#0,d0
		move.w	#bytesToLcnt(OM_PLANE_COLUMNS*28*2),d1

.clear:
		move.l	d0,(a5)
		dbf	d1,.clear

		bsr.w	OM_DrawTitle

		move.w	(sp)+,d0
		subq.w	#1,d0
		moveq	#1,d1
		bsr.w	OM_FindLine
		move.w	d0,(OM_selected).l
		clr.w	(OM_scroll).l
		bsr.w	OM_ScrollToSelected
		bsr.s	OM_DrawBody

		lea	OM_ControlsText(pc),a0
		moveq	#(OM_SCREEN_COLUMNS-39)/2,d0
		cmpi.w	#OM_MAIN_PAGES,(OM_page).l
		blo.s	.footer
		lea	OM_SubControlsText(pc),a0
		moveq	#(OM_SCREEN_COLUMNS-27)/2,d0
		cmpi.w	#OM_PAGE_CODES,(OM_page).l
		blo.s	.footer
		lea	OM_CodeControlsText(pc),a0
		moveq	#(OM_SCREEN_COLUMNS-39)/2,d0
		cmpi.w	#OM_PAGE_MY_CODES,(OM_page).l
		bne.s	.footer
		lea	OM_MyControlsText(pc),a0
		moveq	#(OM_SCREEN_COLUMNS-34)/2,d0

.footer:
		moveq	#OM_FOOTER_ROW,d1
		moveq	#0,d2
		moveq	#0,d3
		bsr.w	OM_DrawText
		bsr.w	OM_StartTicker
		move	#$2300,sr
		rts
; End of function OM_OpenPage

; =============== S U B R O U T I N E =======================================
; Every line that is in sight, blank rows and all, and arrows where there is more
; above or below. Interrupts must be off.

OM_DrawBody:
		lea	(VDP_data_port).l,a5
		move.l	#vdpComm(VRAM_Plane_A_Name_Table+(OM_BODY_ROW*OM_PLANE_COLUMNS*2),VRAM,WRITE),(VDP_control_port).l
		moveq	#0,d0
		move.w	#bytesToLcnt(OM_PLANE_COLUMNS*OM_BODY_ROWS*2),d1

.clear:
		move.l	d0,(a5)
		dbf	d1,.clear

		moveq	#0,d0

.draw:
		move.w	d0,-(sp)
		bsr.w	OM_DrawLine
		move.w	(sp)+,d0
		addq.w	#1,d0
		cmp.w	(OM_line_count).l,d0
		blo.s	.draw

		tst.w	(OM_scroll).l
		beq.s	.top
		move.l	#vdpComm(VRAM_Plane_A_Name_Table+(OM_BODY_ROW*OM_PLANE_COLUMNS*2)+(OM_ARROW_COLUMN*2),VRAM,WRITE),(VDP_control_port).l
		move.w	#OM_GLYPH_TILE+$A,(a5)

.top:
		move.w	(OM_line_count).l,d0
		lsl.w	#2,d0
		lea	(OM_lines).l,a0
		movea.l	-4(a0,d0.w),a0
		moveq	#0,d0
		move.b	OM_RECORD_ROW(a0),d0		; the page's last row
		sub.w	(OM_scroll).l,d0
		cmpi.w	#OM_BODY_ROWS,d0
		blo.s	.bottom
		move.l	#vdpComm(VRAM_Plane_A_Name_Table+((OM_BODY_ROW+OM_BODY_ROWS-1)*OM_PLANE_COLUMNS*2)+(OM_ARROW_COLUMN*2),VRAM,WRITE),(VDP_control_port).l
		move.w	#OM_GLYPH_TILE+$B,(a5)

.bottom:
		rts
; End of function OM_DrawBody

; =============== S U B R O U T I N E =======================================
; Scrolls just enough to show the chosen line and the row above it, which may be
; its heading. Z clear if that moved the page. Keeps d0 and d6.

OM_ScrollToSelected:
		move.w	d0,-(sp)
		move.w	(OM_scroll).l,d2
		move.w	d2,d3
		bsr.w	OM_GetSelected
		moveq	#0,d1
		move.b	OM_RECORD_ROW(a0),d1
		move.w	d1,d0
		beq.s	.first
		subq.w	#1,d0

.first:
		cmp.w	d2,d0
		bge.s	.notabove
		move.w	d0,d2

.notabove:
		subi.w	#OM_BODY_ROWS-1,d1
		cmp.w	d2,d1
		ble.s	.notbelow
		move.w	d1,d2

.notbelow:
		move.w	(sp)+,d0
		move.w	d2,(OM_scroll).l
		cmp.w	d3,d2
		rts
; End of function OM_ScrollToSelected

; =============== S U B R O U T I N E =======================================
; "DCRSDK OPTIONS - " and the page's name, then "(PAGE 1/3)" on the main pages, centred.

OM_DrawTitle:
		move.w	(OM_page).l,d0
		bsr.w	OM_GetPage			; a1 = page
		lea	(OM_ticker_text).l,a2		; built here before the ticker needs it
		cmpi.w	#OM_PAGE_CODES,(OM_page).l
		bhs.s	.codes
		lea	OM_TitleText(pc),a0
		bsr.w	OM_AppendText

.codes:
		movea.l	OM_PAGE_NAME(a1),a0
		bsr.w	OM_AppendText
		move.w	(OM_page).l,d0
		cmpi.w	#OM_PAGE_CODES,d0
		blo.s	.notcodes
		lea	OM_CodePageText(pc),a0
		move.w	d0,-(sp)
		bsr.w	OM_AppendText
		move.w	(sp)+,d0
		subi.b	#OM_PAGE_CODES-OM_FONT_DIGITS-1,d0
		move.b	d0,(a2)+
		move.b	#OM_GLYPH_TILE,(a2)+		; the slash
		move.b	#OM_FONT_DIGITS+OM_CODE_PAGES,(a2)+
		bra.s	.named

.notcodes:
		cmpi.w	#OM_MAIN_PAGES,d0
		bhs.s	.named
		bsr.w	OM_CountMainPages
		lea	OM_PageText(pc),a0
		move.w	d0,-(sp)
		bsr.w	OM_AppendText
		move.w	(sp)+,d0
		addi.b	#OM_FONT_DIGITS+1,d0
		move.b	d0,(a2)+
		move.b	#OM_GLYPH_TILE,(a2)+		; the slash
		addi.b	#OM_FONT_DIGITS,d2
		move.b	d2,(a2)+
		move.b	#OM_GLYPH_TILE+4,(a2)+		; the bracket

.named:
		st	(a2)
		move.l	a2,d0
		subi.l	#OM_ticker_text,d0		; length
		neg.w	d0
		addi.w	#OM_SCREEN_COLUMNS,d0
		lsr.w	#1,d0
		moveq	#OM_TITLE_ROW,d1
		moveq	#0,d2
		moveq	#0,d3
		lea	(OM_ticker_text).l,a0
		bra.w	OM_DrawText
; End of function OM_DrawTitle

; =============== S U B R O U T I N E =======================================
; Draws line d0, if it is in sight. Interrupts must be off.

OM_DrawLine:
		cmp.w	(OM_selected).l,d0
		seq	d7				; d7 = set if chosen
		lsl.w	#2,d0
		lea	(OM_lines).l,a0
		movea.l	(a0,d0.w),a3			; a3 = record
		moveq	#0,d1
		move.b	OM_RECORD_ROW(a3),d1
		sub.w	(OM_scroll).l,d1
		cmpi.w	#OM_BODY_ROWS,d1
		bhs.w	OM_DrawText.done
		addq.w	#OM_BODY_ROW,d1
		lea	OM_RECORD_LABEL(a3),a0
		cmpi.b	#OM_KIND_HEADING,OM_RECORD_KIND(a3)
		bne.s	.option
		moveq	#OM_HEADING_COLUMN,d0
		moveq	#0,d2
		moveq	#0,d3
		bra.w	OM_DrawText
; ---------------------------------------------------------------------------

.option:
		moveq	#0,d3				; white
		tst.b	OM_RECORD_READY(a3)
		bne.s	.ready
		move.w	#palette_line_1,d3		; not in the game yet

.ready:
		tst.b	d7
		beq.s	.coloured
		move.w	#palette_line_3,d3		; chosen

.coloured:
		moveq	#OM_LABEL_COLUMN,d0
		moveq	#OM_VALUE_COLUMN-OM_LABEL_COLUMN,d2
		cmpi.b	#OM_KIND_MYCODE,OM_RECORD_KIND(a3)
		bne.s	.label
		moveq	#0,d0
		move.b	OM_RECORD_OPTION(a3),d0
		bsr.w	OM_MyCodeText			; a0 = its line, a1 = its value
		movea.l	a1,a4
		moveq	#OM_LABEL_COLUMN,d0
		bsr.w	OM_DrawText
		movea.l	a4,a0
		bra.s	.drawvalue

.label:
		bsr.w	OM_DrawText

		cmpi.b	#OM_KIND_SUBPAGE,OM_RECORD_KIND(a3)
		bne.s	.value
		lea	OM_MoreText(pc),a0
		bra.s	.drawvalue

.value:
		moveq	#0,d0
		move.b	OM_RECORD_OPTION(a3),d0
		cmpi.b	#OM_KIND_CODE,OM_RECORD_KIND(a3)
		bne.s	.setting
		bsr.w	DCRSDK_GetCode
		bra.s	.values

.setting:
		lea	(DCRSDK_options).w,a2
		move.b	(a2,d0.w),d4
		bsr.w	DCRSDK_GetOptionInfo

.values:
		lea	1(a1),a0

.findvalue:
		subq.b	#1,d4
		bcs.s	.drawvalue

.skip:
		tst.b	(a0)+
		bpl.s	.skip
		bra.s	.findvalue

.drawvalue:
		moveq	#OM_VALUE_COLUMN,d0
		moveq	#OM_VALUE_WIDTH,d2
; End of function OM_DrawLine

; =============== S U B R O U T I N E =======================================
; Writes the text at a0 to plane A, column d0, row d1, in palette line d3, padded
; with spaces to d2 characters. Interrupts must be off. Keeps d1, d3 and d7.

OM_DrawText:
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
		bmi.s	.pad
		add.w	d3,d5
		move.w	d5,(a5)
		subq.w	#1,d2
		bra.s	.letter

.pad:
		tst.w	d2
		ble.s	.done
		move.w	#0,(a5)
		subq.w	#1,d2
		bra.s	.pad

.done:
		rts
; End of function OM_DrawText

; =============== S U B R O U T I N E =======================================
; Copies the text at a0 to a2, without its end mark.

OM_AppendText:
		move.b	(a0)+,d0
		bmi.s	.done
		move.b	d0,(a2)+
		bra.s	OM_AppendText

.done:
		rts
; End of function OM_AppendText

; =============== S U B R O U T I N E =======================================
; The next line from d0 that can be chosen, in direction d1 (1 or -1), wrapping.

OM_FindLine:
		move.w	(OM_line_count).l,d2
		move.w	d2,d3				; tries left

.next:
		add.w	d1,d0
		bpl.s	.notbelow
		move.w	d2,d0
		subq.w	#1,d0

.notbelow:
		cmp.w	d2,d0
		blo.s	.notabove
		moveq	#0,d0

.notabove:
		move.w	d0,d4
		lsl.w	#2,d4
		lea	(OM_lines).l,a0
		movea.l	(a0,d4.w),a0
		cmpi.b	#OM_KIND_HEADING,OM_RECORD_KIND(a0)
		bne.s	.found
		dbf	d3,.next

.found:
		rts
; End of function OM_FindLine

; =============== S U B R O U T I N E =======================================
; a0 = the chosen line's record. Keeps d0-d7.

OM_GetSelected:
		move.w	d0,-(sp)
		move.w	(OM_selected).l,d0
		lsl.w	#2,d0
		lea	(OM_lines).l,a0
		movea.l	(a0,d0.w),a0
		move.w	(sp)+,d0
		rts

; a1 = the entry of page d0. Keeps d0.
OM_GetPage:
		move.w	d0,-(sp)
		mulu.w	#OM_PAGE_SIZE,d0
		lea	OM_Pages(pc),a1
		adda.w	d0,a1
		move.w	(sp)+,d0
		rts

; d2 = how many main pages are shown
OM_CountMainPages:
		moveq	#OM_MAIN_PAGES-1,d2
		tst.b	(DCRSDK_options+OPT_CHEATS_UNLOCKED).w
		beq.s	.done
		addq.w	#1,d2

.done:
		rts

; =============== S U B R O U T I N E =======================================
; Starts the ticker with the chosen line's text. Interrupts must be off.

OM_StartTicker:
		bsr.s	OM_GetSelected
		lea	(OM_ticker_text).l,a2
		movea.l	a0,a3
		tst.b	OM_RECORD_READY(a3)
		bne.s	.ready
		lea	OM_NotReadyText(pc),a0
		bsr.w	OM_AppendText

.ready:
		lea	(OM_MyCodeHelp).l,a0
		cmpi.b	#OM_KIND_MYCODE,OM_RECORD_KIND(a3)
		beq.s	.text
		cmpi.b	#OM_KIND_CODE,OM_RECORD_KIND(a3)
		bne.s	.notcode
		moveq	#0,d0
		move.b	OM_RECORD_OPTION(a3),d0
		bsr.w	OM_AppendCodeText

.notcode:
		lea	OM_RECORD_LABEL(a3),a0

.skiplabel:
		tst.b	(a0)+
		bpl.s	.skiplabel			; the help text follows the label

.text:
		bsr.w	OM_AppendText
		bsr.s	.gap
		move.l	a2,d0
		subi.l	#OM_ticker_text,d0
		move.w	d0,(OM_ticker_length).l
		clr.w	(OM_ticker_read).l
		clr.w	(OM_ticker_pixel).l
		move.w	#OM_TICKER_DELAY,(OM_ticker_wait).l

		; fill the whole row, from the second column
		lea	(VDP_data_port).l,a5
		move.l	#vdpComm(VRAM_Plane_A_Name_Table+(OM_TICKER_ROW*OM_PLANE_COLUMNS*2),VRAM,WRITE),(VDP_control_port).l
		move.w	#0,(a5)
		moveq	#OM_PLANE_COLUMNS-2,d2

.fill:
		bsr.s	OM_NextTickerLetter
		ori.w	#high_priority,d0		; in front of the band
		move.w	d0,(a5)
		dbf	d2,.fill
		moveq	#0,d0
		bra.w	OM_ScrollTickerRow
; ---------------------------------------------------------------------------

.gap:
		moveq	#OM_TICKER_GAP-1,d0

.blank:
		clr.b	(a2)+
		dbf	d0,.blank
		rts
; End of function OM_StartTicker

; =============== S U B R O U T I N E =======================================
; d0 = the ticker's next letter, starting again after the last.

OM_NextTickerLetter:
		move.w	(OM_ticker_read).l,d1
		lea	(OM_ticker_text).l,a0
		moveq	#0,d0
		move.b	(a0,d1.w),d0
		addq.w	#1,d1
		cmp.w	(OM_ticker_length).l,d1
		blo.s	.store
		moveq	#0,d1

.store:
		move.w	d1,(OM_ticker_read).l
		rts
; End of function OM_NextTickerLetter

; =============== S U B R O U T I N E =======================================
; Moves the ticker a pixel. Every 8 pixels a column has left the screen, and the
; next letter goes there: the row wraps round, so it comes back on the right.

OM_MoveTicker:
		tst.w	(OM_ticker_wait).l
		beq.s	.move
		subq.w	#1,(OM_ticker_wait).l
		rts

.move:
		addq.w	#1,(OM_ticker_pixel).l
		move.w	(OM_ticker_pixel).l,d2
		move.w	d2,d0
		andi.w	#7,d0
		bne.s	.scroll
		move.w	d2,d3
		lsr.w	#3,d3
		subq.w	#1,d3
		andi.w	#OM_PLANE_COLUMNS-1,d3		; the column that has just left
		add.w	d3,d3
		swap	d3
		clr.w	d3
		addi.l	#vdpComm(VRAM_Plane_A_Name_Table+(OM_TICKER_ROW*OM_PLANE_COLUMNS*2),VRAM,WRITE),d3
		bsr.s	OM_NextTickerLetter
		ori.w	#high_priority,d0
		move	#$2700,sr
		move.l	d3,(VDP_control_port).l
		move.w	d0,(VDP_data_port).l
		move	#$2300,sr

.scroll:
		move.w	d2,d0
		neg.w	d0
; End of function OM_MoveTicker

; Sets plane A's scroll to d0 on the ticker's 8 lines. The V-int sends the table.
OM_ScrollTickerRow:
		lea	(H_scroll_buffer+(OM_TICKER_ROW*8*4)).w,a1
		moveq	#8-1,d1

.line:
		move.w	d0,(a1)
		addq.w	#4,a1
		dbf	d1,.line
		rts
