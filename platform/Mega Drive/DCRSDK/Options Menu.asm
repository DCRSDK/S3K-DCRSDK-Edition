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
OM_BAND_TOP =		204	; the ticker is on a band in shadow, 16 lines from this one
OM_V_COUNTER =		$C00008	; the line the screen is at
OM_TICKER_TILE =	$680	; its letters, between the planes, a row as wide as the screen
OM_BAND_TILE =		OM_TICKER_TILE+OM_SCREEN_COLUMNS	; 8, all in the colour that makes a shadow
OM_ARROW_COLUMN =	38
OM_HEADING_COLUMN =	4
OM_LABEL_COLUMN =	6
OM_VALUE_COLUMN =	29
OM_NUMBER_COLUMN =	3	; before a line of MY CODES
OM_VALUE_WIDTH =	11
OM_SCREEN_COLUMNS =	40
OM_PLANE_COLUMNS =	64
OM_TICKER_GAP =		12	; blank columns between texts
OM_TICKER_MAX =		$280
OM_MOST_LINES =		$80

; The screen's variables are in the chunk table, which nothing else uses here.
OM_page =		ramaddr($FF4000)	; word
OM_selected =		OM_page+2		; word ; index in OM_lines
OM_line_count =		OM_page+4		; word
OM_parent_selected =	OM_page+6		; word ; the line that opened the current sub-page
OM_ticker_length =	OM_page+8		; word
OM_ticker_x =		OM_page+$A		; word ; where its text starts, from the screen's left
OM_rows =		OM_page+$C		; word ; how many rows of a page are in sight
OM_halved =		OM_page+$E		; byte ; set if they are half a row lower
OM_next_halved =	OM_page+$F		; byte ; and whether the page drawn next is
OM_scroll =		OM_page+$100		; word ; the first row shown of a long page
OM_drawn =		OM_page+$102		; byte ; set if OM_plane has changed
OM_lines =		OM_page+$500		; OM_MOST_LINES longs ; the records of the page's lines
OM_ticker_text =	OM_page+$110		; OM_TICKER_MAX bytes
OM_font =		ramaddr($FF1000)	; from OM_FONT_DIGITS on
OM_GLYPHS_PLACE =	tiles_to_bytes(OM_GLYPH_TILE-OM_FONT_DIGITS)	; in it
OM_ticker_tiles =	ramaddr($FF2000)
OM_plane =		ramaddr($FF3000)	; plane A as it will be: all drawing is here

; ---------------------------------------------------------------------------

DCRSDK_OptionsMenu:
		jsr	(Pal_FadeToBlack).l
		bsr.w	OM_SetUpScreen
		bra.w	OM_Start

; =============== S U B R O U T I N E =======================================
; The level select's background and font. The edition selector uses it too. Leaves interrupts and the display off.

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
		move.w	#$8B00,(a6)
		jsr	(Init_SpriteTable).l
		clearRAM	Sprite_table_input,(Sprite_table_input_end-Sprite_table_input)
		clearRAM	Object_RAM,(Kos_decomp_buffer-Object_RAM)
		clr.w	(DMA_queue).w
		move.l	#DMA_queue,(DMA_queue_slot).w

		bsr.s	OM_LoadFont
		lea	(OM_font).l,a0
		lea	(VDP_data_port).l,a5
		move.l	#vdpComm(tiles_to_bytes(OM_FONT_DIGITS),VRAM,WRITE),(VDP_control_port).l
		move.w	#bytesToLcnt(OM_GLYPHS_PLACE+(OM_Glyphs_End-OM_Glyphs)),d0

.font:
		move.l	(a0)+,(a5)
		dbf	d0,.font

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

; =============== S U B R O U T I N E =======================================
; To OM_font: the level select's font, then the punctuation it lacks

OM_LoadFont:
		lea	(ArtNem_S22POptions).l,a0
		lea	(OM_font).l,a4
		jsr	(Nem_Decomp_To_RAM).l
		lea	OM_Glyphs(pc),a0
		lea	(OM_font+OM_GLYPHS_PLACE).l,a1
		move.w	#bytesToLcnt(OM_Glyphs_End-OM_Glyphs),d0

.glyphs:
		move.l	(a0)+,(a1)+
		dbf	d0,.glyphs
		lea	(OM_font+tiles_to_bytes(OM_FULL_STOP-OM_FONT_DIGITS)).l,a0
		moveq	#8-1,d0

.fullstop:
		move.l	(a0),d1				; from the middle of its tile to the left
		lsl.l	#8,d1
		lsl.l	#4,d1
		move.l	d1,(a0)+
		dbf	d0,.fullstop
		rts
; End of function OM_LoadFont

; ---------------------------------------------------------------------------

OM_Start:
		bsr.w	DCRSDK_OptionsLoadCodes
		move.w	#$AAA,(Target_palette_line_2+$C).w	; line 1's text colour: not in the game yet

; The ticker's band is sprites in the colour that puts what is behind them in shadow, so it has
; no edges to come out wrong on a console. All of plane A is in front, or everything would be.
		move.l	#vdpComm(VRAM_Plane_A_Name_Table,VRAM,WRITE),(VDP_control_port).l
		move.l	#(high_priority<<16)|high_priority,d1
		move.w	#bytesToLcnt(OM_PLANE_COLUMNS*32*2),d0

.front:
		move.l	d1,(VDP_data_port).l
		dbf	d0,.front
		move.l	#vdpComm(VRAM_Plane_A_Name_Table+(OM_TICKER_ROW*OM_PLANE_COLUMNS*2),VRAM,WRITE),(VDP_control_port).l
		move.w	#make_art_tile(OM_TICKER_TILE,0,1),d1
		moveq	#OM_SCREEN_COLUMNS-1,d0

.letters:
		move.w	d1,(VDP_data_port).l
		addq.w	#1,d1
		dbf	d0,.letters
		move.l	#vdpComm(tiles_to_bytes(OM_BAND_TILE),VRAM,WRITE),(VDP_control_port).l
		moveq	#-1,d1
		moveq	#bytesToLcnt(tiles_to_bytes(8)),d0

.band:
		move.l	d1,(VDP_data_port).l
		dbf	d0,.band

		lea	(Sprite_table).w,a1
		moveq	#1,d1				; link, then what comes after x position
		move.w	#$80,d3
		moveq	#OM_SCREEN_COLUMNS/4-1,d0

.sprite:
		move.w	#$80+OM_BAND_TOP,(a1)+
		move.b	#$D,(a1)+			; 4x2 tiles
		move.b	d1,(a1)+
		move.w	#make_art_tile(OM_BAND_TILE,3,0),(a1)+
		move.w	d3,(a1)+
		addq.w	#1,d1
		addi.w	#$20,d3
		dbf	d0,.sprite
		clr.b	-5(a1)				; the last one
		move.w	#$8C89,(VDP_control_port).l
		move.w	#$4EF9,(H_int_jump).w
		move.l	#OM_HInt,(H_int_addr).w
		move.w	#$8A03,(H_int_counter_command).w	; every four lines
		move.w	#$8A03,(VDP_control_port).l
		move.w	#$8014,(VDP_control_port).l
		move.w	#$8B02,(VDP_control_port).l	; each row scrolls by itself, for the controls

		clr.w	(OM_page).l
		clr.w	(OM_halved).l			; and OM_next_halved
		move	#$2300,sr
		moveq	#0,d0
		bsr.w	OM_OpenPage

		moveq	#signextendB(mus_Credits3),d0
		jsr	(Play_Music).l
		bsr.w	OM_NextFrame
		move.w	(VDP_reg_1_command).w,d0
		ori.b	#$40,d0
		move.w	d0,(VDP_control_port).l		; display on
		jsr	(Pal_FadeFromBlack).l

OM_MainLoop:
		bsr.w	OM_NextFrame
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

; =============== S U B R O U T I N E =======================================
; Moves the ticker and shows the next frame. What was drawn since the last one goes to the
; screen whole, between the two, so it is never seen half drawn; and the interrupts stay on
; while it is drawn, as the ticker's band needs them.

OM_NextFrame:
		bsr.w	OM_MoveTicker
		tst.b	(OM_drawn).l
		beq.s	.same
		clr.b	(OM_drawn).l
		move.l	#OM_plane+(OM_TITLE_ROW*OM_PLANE_COLUMNS*2),d1
		move.w	#VRAM_Plane_A_Name_Table+(OM_TITLE_ROW*OM_PLANE_COLUMNS*2),d2
		move.w	#((OM_FOOTER_ROW-OM_TITLE_ROW)*OM_PLANE_COLUMNS)+OM_SCREEN_COLUMNS,d3
		jsr	(Add_To_DMA_Queue).l

.same:
		move.b	#VInt_ID_16,(V_int_routine).w
		jsr	(Wait_VSync).l
		move.b	(OM_next_halved).l,(OM_halved).l
		lea	(AniPLC_SONICMILES).l,a2
		jmp	(AnimateTiles_DoAniPLC).l
; End of function OM_NextFrame

; ---------------------------------------------------------------------------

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
		move	#$2700,sr
		move.w	#$8004,(VDP_control_port).l	; the band stays as it is: the title fades it out, then
		move.l	#HInt,(H_int_addr).w		; takes its sprites and the shadow away
		move.w	#$8A00+224-1,(H_int_counter_command).w
		move	#$2300,sr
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
		bsr.w	OM_DrawArrows

.ticker:
		bsr.w	OM_StartTicker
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
		bsr.w	OM_DrawLine
		bsr.w	OM_DrawArrows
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
		move.w	(OM_selected).l,d0
		bsr.w	OM_DrawLine
		bsr.w	OM_DrawArrows
		bsr.w	OM_GetSelected
		cmpi.b	#CODE_CHOICE,OM_RECORD_OPTION(a0)
		blo.w	OM_MainLoop
		bsr.w	OM_StartTicker			; the ticker shows the code as chosen
		bra.w	OM_MainLoop

; =============== S U B R O U T I N E =======================================
; Shows OM_page, with the line in d0 chosen, or the first one after it that can be.

OM_OpenPage:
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

		lea	(OM_plane).l,a5
		move.l	#(high_priority<<16)|high_priority,d0
		move.w	#bytesToLcnt(OM_PLANE_COLUMNS*28*2),d1

.clear:
		move.l	d0,(a5)+
		dbf	d1,.clear

		bsr.w	OM_DrawTitle

		move.w	(sp)+,d0
		subq.w	#1,d0
		moveq	#1,d1
		bsr.w	OM_FindLine
		move.w	d0,(OM_selected).l
		clr.w	(OM_scroll).l
		moveq	#OM_BODY_ROWS,d1
		clr.b	(OM_next_halved).l
		cmpi.w	#OM_PAGE_VISUAL_FIXES,(OM_page).l
		bne.s	.full
		subq.w	#1,d1				; it scrolls, a blank row between its lines: to have as
		st	(OM_next_halved).l		; much above as below, half a row lower

.full:
		move.w	d1,(OM_rows).l
		bsr.w	OM_ScrollToSelected
		bsr.s	OM_DrawBody

		lea	OM_ControlsText(pc),a0
		cmpi.w	#OM_MAIN_PAGES,(OM_page).l
		blo.s	.footer
		lea	OM_SubControlsText(pc),a0
		cmpi.w	#OM_PAGE_CODES,(OM_page).l
		blo.s	.footer
		lea	OM_CodeControlsText(pc),a0
		cmpi.w	#OM_PAGE_MY_CODES,(OM_page).l
		bne.s	.footer
		lea	OM_MyControlsText(pc),a0

.footer:
		bsr.w	OM_DrawFooter
		bra.w	OM_StartTicker
; End of function OM_OpenPage

; =============== S U B R O U T I N E =======================================
; Every line that is in sight, blank rows and all, and arrows where there is more
; above or below. Keeps d6.

OM_DrawBody:
		lea	(OM_plane+(OM_BODY_ROW*OM_PLANE_COLUMNS*2)).l,a5
		move.l	#(high_priority<<16)|high_priority,d0
		move.w	#bytesToLcnt(OM_PLANE_COLUMNS*OM_BODY_ROWS*2),d1

.clear:
		move.l	d0,(a5)+
		dbf	d1,.clear

		moveq	#0,d0

.draw:
		move.w	d0,-(sp)
		bsr.w	OM_DrawLine
		move.w	(sp)+,d0
		addq.w	#1,d0
		cmp.w	(OM_line_count).l,d0
		blo.s	.draw

; The arrows alone, for after a line on their row is drawn again
OM_DrawArrows:
		st	(OM_drawn).l
		tst.w	(OM_scroll).l
		beq.s	.top
		move.w	#high_priority+OM_GLYPH_TILE+$A,(OM_plane+(OM_BODY_ROW*OM_PLANE_COLUMNS*2)+(OM_ARROW_COLUMN*2)).l

.top:
		move.w	(OM_line_count).l,d0
		lsl.w	#2,d0
		lea	(OM_lines).l,a0
		movea.l	-4(a0,d0.w),a0
		moveq	#0,d0
		move.b	OM_RECORD_ROW(a0),d0		; the page's last row
		sub.w	(OM_scroll).l,d0
		move.w	(OM_rows).l,d1
		cmp.w	d1,d0
		blo.s	.bottom
		lsl.w	#7,d1				; OM_PLANE_COLUMNS*2
		lea	(OM_plane+((OM_BODY_ROW-1)*OM_PLANE_COLUMNS*2)+(OM_ARROW_COLUMN*2)).l,a5
		move.w	#high_priority+OM_GLYPH_TILE+$B,(a5,d1.w)

.bottom:
		rts
; End of function OM_DrawBody

; =============== S U B R O U T I N E =======================================
; Scrolls just enough to show the chosen line, and its heading if that is above it. Z clear
; if that moved the page. Keeps d0 and d6.

OM_ScrollToSelected:
		move.w	(OM_scroll).l,d2
		move.w	d2,d3
		bsr.w	OM_GetSelected
		moveq	#0,d1
		move.b	OM_RECORD_ROW(a0),d1
		cmp.w	d2,d1
		bge.s	.notabove
		move.w	d1,d2
		move.w	(OM_selected).l,d1
		beq.s	.moved
		lsl.w	#2,d1
		lea	(OM_lines).l,a0
		movea.l	-4(a0,d1.w),a0
		cmpi.b	#OM_KIND_HEADING,OM_RECORD_KIND(a0)
		bne.s	.moved
		moveq	#0,d2
		move.b	OM_RECORD_ROW(a0),d2
		bra.s	.moved

.notabove:
		sub.w	(OM_rows).l,d1
		addq.w	#1,d1
		cmp.w	d2,d1
		ble.s	.moved
		move.w	d1,d2

.moved:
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
; Draws line d0, if it is in sight.

OM_DrawLine:
		cmp.w	(OM_selected).l,d0
		seq	d7				; d7 = set if chosen
		lsl.w	#2,d0
		lea	(OM_lines).l,a0
		movea.l	(a0,d0.w),a3			; a3 = record
		moveq	#0,d1
		move.b	OM_RECORD_ROW(a3),d1
		sub.w	(OM_scroll).l,d1
		cmp.w	(OM_rows).l,d1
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
		moveq	#OM_NUMBER_COLUMN,d0
		moveq	#OM_VALUE_COLUMN-OM_NUMBER_COLUMN,d2
		bsr.w	OM_DrawText
		movea.l	a4,a0
		bra.s	.drawvalue

.label:
		bsr.w	OM_DrawText

		cmpi.b	#OM_KIND_SUBPAGE,OM_RECORD_KIND(a3)
		bne.s	.value
		lea	(OM_NoText).l,a0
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
; with spaces to d2 characters. Keeps d1, d3 and d7.

OM_DrawText:
		st	(OM_drawn).l
		lea	(OM_plane).l,a5
		move.w	d1,d4
		lsl.w	#7,d4
		add.w	d0,d4
		add.w	d0,d4
		adda.w	d4,a5

.letter:
		moveq	#0,d5
		move.b	(a0)+,d5
		bmi.s	.pad
		add.w	d3,d5
		ori.w	#high_priority,d5
		move.w	d5,(a5)+
		subq.w	#1,d2
		bra.s	.letter

.pad:
		tst.w	d2
		ble.s	.done
		move.w	#high_priority,(a5)+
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
		btst	#0,(DCRSDK_options+OPT_CHEATS_UNLOCKED).w
		beq.s	.done
		addq.w	#1,d2

.done:
		rts

; =============== S U B R O U T I N E =======================================
; Starts the ticker with the chosen line's text.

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
		move.w	#OM_SCREEN_COLUMNS*8,(OM_ticker_x).l	; from the right edge
		rts
; ---------------------------------------------------------------------------

.gap:
		moveq	#OM_TICKER_GAP-1,d0

.blank:
		clr.b	(a2)+
		dbf	d0,.blank
		rts
; End of function OM_StartTicker

; =============== S U B R O U T I N E =======================================
; Moves the ticker a pixel, and draws the part of its text that is on the screen

OM_MoveTicker:
		move.w	(OM_ticker_length).l,d5
		move.w	(OM_ticker_x).l,d0
		subq.w	#1,d0
		move.w	d5,d1
		lsl.w	#3,d1
		add.w	d0,d1
		bgt.s	.notover
		move.w	d1,d0				; round again

.notover:
		move.w	d0,(OM_ticker_x).l
		neg.w	d0
		moveq	#7,d2
		and.w	d0,d2
		lsl.w	#2,d2				; how far left each tile's letter is, in bits
		moveq	#32,d3
		sub.w	d2,d3				; and how far right the next one
		asr.w	#3,d0
		move.w	d0,d4				; the first column's letter: none if it is below 0
		lea	(OM_ticker_text).l,a3
		lea	(OM_ticker_tiles).l,a2
		bsr.w	OM_TickerLetter
		moveq	#OM_SCREEN_COLUMNS-1,d6

.tile:
		movea.l	a1,a0
		addq.w	#1,d4
		bsr.w	OM_TickerLetter
		moveq	#8-1,d7

.row:
		move.l	(a0)+,d0
		lsl.l	d2,d0
		move.l	(a1)+,d1
		lsr.l	d3,d1
		or.l	d1,d0
		move.l	d0,(a2)+
		dbf	d7,.row
		lea	-$20(a1),a1
		dbf	d6,.tile

		move.l	#OM_ticker_tiles,d1
		move.w	#tiles_to_bytes(OM_TICKER_TILE),d2
		move.w	#bytesToWcnt(tiles_to_bytes(OM_SCREEN_COLUMNS))+1,d3
		jmp	(Add_To_DMA_Queue).l
; ---------------------------------------------------------------------------
; a1 = the picture of letter d4 of the ticker's text, a3, which comes round again after d5.
; Trashes d0

OM_TickerLetter:
		cmp.w	d5,d4
		blt.s	.inside
		sub.w	d5,d4

.inside:
		lea	(LS_Blank).l,a1
		moveq	#0,d0
		tst.w	d4
		bmi.s	.blank
		move.b	(a3,d4.w),d0
		beq.s	.blank
		lsl.w	#5,d0
		lea	(OM_font-tiles_to_bytes(OM_FONT_DIGITS)).l,a1
		adda.w	d0,a1

.blank:
		rts
; End of function OM_MoveTicker

; ---------------------------------------------------------------------------
; Every four lines: a page that is half a row lower is so between its title and the controls

OM_HInt:
		tst.b	(OM_halved).l
		beq.s	.done
		move.l	d0,-(sp)
		move.b	(OM_V_COUNTER).l,d0
		subi.b	#(OM_BODY_ROW*8)-1,d0
		cmpi.b	#((OM_FOOTER_ROW-OM_BODY_ROW)*8)-4,d0
		scs	d0
		ext.w	d0
		andi.w	#-4,d0
		move.l	#vdpComm($0000,VSRAM,WRITE),(VDP_control_port).l
		move.w	d0,(VDP_data_port).l
		move.l	(sp)+,d0

.done:
		rte
