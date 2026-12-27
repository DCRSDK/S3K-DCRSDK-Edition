; ===========================================================================
; DCRSDK Edition: the splash screen, CREDITS on the edition selector, and the screen for
; finishing the game with all 14 Emeralds
;
; 68000 version of src/dcrsdk_credits_screen.c. The pictures are on the planes, in shadow
; behind words, which are sprites of high priority. They are packed by
; tools/build_credits_art_md.py, which says how.
;
; The splash screen's sound is Splash.pcm, from tools/build_sound_md.c. The sound
; driver makes room for a small player, and is loaded again afterwards. While it plays
; nothing may stop the Z80 or hold the bus for long, so there are no interrupts or DMA.
; ===========================================================================

CS_TEXT_TILE =		$2C0			; after either picture's tiles
CS_WHITE =		1			; each two colours of line 4: letters, then shadow
CS_YELLOW =		3
CS_BLUE =		5
CS_PALETTE_SIZE =	$80
CS_MAPS_SIZE =		40*28*2*2

; =============== S U B R O U T I N E =======================================
; The display and interrupts off, everything cleared, 320 across with shadow on

CS_Begin:
		move	#$2700,sr
		lea	(VDP_control_port).l,a6
		move.w	(VDP_reg_1_command).w,d0
		andi.b	#$BF,d0
		move.w	d0,(a6)
		jsr	(Clear_DisplayData).l
		jsr	(Clear_Nem_Queue).l
		clr.w	(Kos_decomp_queue_count).w
		lea	(VDP_control_port).l,a6
		move.l	#$80048230,(a6)
		move.l	#$84078700,(a6)
		move.l	#$8C899001,(a6)
		move.w	#$8B00,(a6)
		clr.w	(DMA_queue).w
		move.l	#DMA_queue,(DMA_queue_slot).w
		jmp	(Init_SpriteTable).l
; End of function CS_Begin

; =============== S U B R O U T I N E =======================================
; The picture packed at a0: its palette to Target_palette, tiles from 0, and both planes

CS_Picture:
		lea	(RAM_start).l,a1
		jsr	(Kos_Decomp).l
		lea	-CS_MAPS_SIZE(a1),a3
		lea	(RAM_start).l,a0
		lea	(Target_palette).w,a1
		moveq	#bytesToLcnt(CS_PALETTE_SIZE),d0

.palette:
		move.l	(a0)+,(a1)+
		dbf	d0,.palette

		lea	(VDP_data_port).l,a6
		move.l	#vdpComm($0000,VRAM,WRITE),VDP_control_port-VDP_data_port(a6)

.tile:
		moveq	#8-1,d1

.row:
		move.b	(a0),d0				; its bytes are in columns
		lsl.w	#8,d0
		move.b	8(a0),d0
		swap	d0
		move.b	16(a0),d0
		lsl.w	#8,d0
		move.b	24(a0),d0
		move.l	d0,(a6)
		addq.w	#1,a0
		dbf	d1,.row
		lea	24(a0),a0
		cmpa.l	a3,a0
		blo.s	.tile

		moveq	#0,d3				; the last tile
		move.l	#vdpComm(VRAM_Plane_B_Name_Table,VRAM,WRITE),d1
		bsr.s	.plane
		move.l	#vdpComm(VRAM_Plane_A_Name_Table,VRAM,WRITE),d1

.plane:
		moveq	#28-1,d2

.maprow:
		move.l	d1,VDP_control_port-VDP_data_port(a6)
		moveq	#40-1,d4

.cell:
		move.w	(a0)+,d0
		beq.s	.send				; an empty one
		cmpi.w	#$8000,d0
		beq.s	.again
		add.w	d0,d3

.again:
		move.w	d3,d0

.send:
		move.w	d0,(a6)
		dbf	d4,.cell
		addi.l	#$80<<16,d1
		dbf	d2,.maprow
		rts
; End of function CS_Picture

; =============== S U B R O U T I N E =======================================
; The display on, and fades in

CS_FadeIn:
		move	#$2300,sr
		bsr.s	CS_Frame
		move.w	(VDP_reg_1_command).w,d0
		ori.b	#$40,d0
		move.w	d0,(VDP_control_port).l
		jmp	(Pal_FadeFromBlack).l
; End of function CS_FadeIn

; d0 = what either player pressed this frame
CS_Frame:
		move.b	#VInt_ID_16,(V_int_routine).w
		jsr	(Wait_VSync).l
		move.b	(Ctrl_1_pressed).w,d0
		or.b	(Ctrl_2_pressed).w,d0
		rts
; End of function CS_Frame

; =============== S U B R O U T I N E =======================================
; CREDITS. Comes with the screen black, and leaves it black. The song starts under the first
; menu's warp: for its start the driver goes without its stop of every sound, and has the
; song's FM5 part wait for the channel, as in a level, until the warp is over

CS_NEXT_STOP =		Z80_RAM+zPlayMusic_DoFade	; call zStopAllSound
CS_FM5 =		Z80_RAM+zFMDACInitBytes+2*5	; how a song's FM5 part starts

DCRSDK_CreditsScreen:
		bsr.w	CS_Begin
		jsr	(OM_LoadFont).l
		lea	CS_Lines(pc),a0
		lea	(Sprite_table).w,a1
		moveq	#0,d6				; sprites so far
		move.w	#make_art_tile(CS_TEXT_TILE,3,1),d7
		move.l	#vdpComm(tiles_to_bytes(CS_TEXT_TILE),VRAM,WRITE),(VDP_control_port).l

.line:
		move.b	(a0)+,d0
		beq.s	.drawn
		bsr.w	CS_DrawLine
		bra.s	.line

.drawn:
		clr.b	-5(a1)				; the last ends the list
		lea	ArtKos_Credits(pc),a0
		bsr.w	CS_Picture
		lea	CS_TextPalette(pc),a0
		lea	(Target_palette_line_4).w,a1
		moveq	#bytesToWcnt(CS_TextPalette_End-CS_TextPalette),d0

.palette:
		move.w	(a0)+,(a1)+
		dbf	d0,.palette

		moveq	#mus_Credits3,d0		; the spare song
		move.b	d0,(DCRSDK_last_music).w
		move.l	#Snd_EndlessSelect,d1
		stopZ80
		jsr	(DCRSDK_SetSong).l
		tst.b	(Z80_RAM+zSFX_FM5).l
		bpl.s	.song				; the warp is over
		clr.b	(CS_NEXT_STOP).l
		clr.b	(CS_NEXT_STOP+1).l
		clr.b	(CS_NEXT_STOP+2).l
		move.b	#$84,(CS_FM5).l
		clr.b	(Z80_RAM+zFadeOutTimeout).l
		clr.b	(Z80_RAM+zTempoSpeedup).l

.song:
		move.b	d0,(Z80_RAM+zMusicNumber).l
		startZ80
		bsr.w	CS_FadeIn
		stopZ80					; and the driver as it was
		move.b	#$CD,(CS_NEXT_STOP).l
		move.b	#zStopAllSound&$FF,(CS_NEXT_STOP+1).l
		move.b	#zStopAllSound>>8,(CS_NEXT_STOP+2).l
		move.b	#$80,(CS_FM5).l
		startZ80

.wait:
		bsr.w	CS_Frame
		andi.b	#button_A_mask|button_B_mask|button_C_mask|button_start_mask,d0
		beq.s	.wait
		moveq	#signextendB(cmd_FadeOut),d0
		jsr	(Play_Music).l
		jmp	(Pal_FadeToBlack).l
; End of function DCRSDK_CreditsScreen

; =============== S U B R O U T I N E =======================================
; The line at a0, whose height is d0: sprites up to four letters wide, to a1. A line has
; its colour, its first letter's place across, and whether there is one under it, in its
; sprites too: that is after it, with as many letters

CS_DrawLine:
		moveq	#0,d1
		move.b	d0,d1
		addi.w	#$80,d1				; y
		moveq	#0,d5
		move.b	(a0)+,d5			; colour
		moveq	#0,d2
		move.b	(a0)+,d2
		add.w	d2,d2				; halves of a letter
		add.w	d2,d2
		addi.w	#$80,d2				; x
		moveq	#0,d3
		move.b	(a0)+,d3			; how far on the line under it is, or 0

.next:
		move.b	(a0),d0
		bmi.s	.end
		or.b	(a0,d3.w),d0
		bne.s	.sprite
		addq.w	#1,a0
		addq.w	#8,d2
		bra.s	.next
; ---------------------------------------------------------------------------

.sprite:
		moveq	#0,d4				; letters before the last that is not a space
		movea.l	a0,a2
		moveq	#0,d0

.count:
		tst.b	(a2)
		bmi.s	.counted
		move.w	d0,-(sp)
		move.b	(a2),d0
		or.b	(a2,d3.w),d0
		tst.b	d0
		movem.w	(sp)+,d0			; keeps the flags
		beq.s	.space
		move.w	d0,d4

.space:
		addq.w	#1,a2
		addq.w	#1,d0
		cmpi.w	#4,d0
		blo.s	.count

.counted:
		move.w	d1,(a1)+
		move.b	d4,d0
		lsl.b	#2,d0
		tst.w	d3
		beq.s	.onehigh
		addq.b	#1,d0

.onehigh:
		move.b	d0,(a1)+
		addq.w	#1,d6
		move.b	d6,(a1)+			; link
		move.w	d7,(a1)+
		move.w	d2,(a1)+

.letter:
		move.b	(a0),d0
		bsr.s	CS_DrawLetter
		tst.w	d3
		beq.s	.nounder
		move.b	(a0,d3.w),d0
		bsr.s	CS_DrawLetter

.nounder:
		addq.w	#1,a0
		addq.w	#8,d2
		dbf	d4,.letter
		bra.s	.next
; ---------------------------------------------------------------------------

.end:
		lea	1(a0,d3.w),a0
		rts
; End of function CS_DrawLine

; =============== S U B R O U T I N E =======================================
; Letter d0 to video memory in colours d5 and d5+1, as tile d7, which goes on to the next.
; The font's have 1 for the letters' shadow, and the rest are the letters

CS_DrawLetter:
		movem.l	d1-d4/a0,-(sp)
		addq.w	#1,d7
		moveq	#0,d1
		move.b	d0,d1
		lsl.w	#5,d1
		lea	(OM_font-tiles_to_bytes(OM_FONT_DIGITS)).l,a0
		adda.w	d1,a0
		tst.b	d0
		bne.s	.notspace
		lea	(LS_Blank).l,a0

.notspace:
		moveq	#8-1,d4

.row:
		move.l	(a0)+,d1
		move.l	d1,d2
		lsr.l	#1,d2
		move.l	d2,d3
		lsr.l	#1,d3
		or.l	d3,d2
		lsr.l	#1,d3
		or.l	d3,d2
		andi.l	#$11111111,d2			; the letter
		andi.l	#$11111111,d1
		not.l	d2
		and.l	d2,d1				; the shadow
		not.l	d2
		andi.l	#$11111111,d2
		or.l	d1,d2
		move.w	d5,d3
		subq.w	#1,d3

.colour:
		add.l	d2,d1
		dbf	d3,.colour
		move.l	d1,(VDP_data_port).l
		dbf	d4,.row
		movem.l	(sp)+,d1-d4/a0
		rts
; End of function CS_DrawLetter

; ---------------------------------------------------------------------------
CS_TextPalette:
		dc.w 0, $EEE, $444, $0EE, $046, $EA6, $620
CS_TextPalette_End:

csline macro y,colour,str
		dc.b y, colour, 40-STRLEN(str), 0
		opttext str
	endm

; and one with another line under it
csline2 macro y,colour,str,under
		dc.b y, colour, 40-STRLEN(str), STRLEN(str)+1
		opttext str
		opttext under
	endm

CS_Lines:
		csline 8,CS_WHITE,"SONIC THE HEDGEHOG 3 & KNUCKLES"
		csline 16,CS_WHITE,"DCRSDK EDITION V1.0.1 (2026.12.27)"
		csline 36,CS_BLUE,"MD PORT CREDITS"
		csline 56,CS_YELLOW,"PROJECT LEAD"
		csline 64,CS_WHITE,"DCRSDK"
		csline 84,CS_YELLOW,"EXTRAS/CLEANUP/CREDITS BGM"
		csline 92,CS_WHITE,"PETER O'HANLON (TONGARA)"
		csline 112,CS_YELLOW,"D.A.R.E CHAIRMAN"
		csline 120,CS_WHITE,"JNMARTIN84"
		csline 140,CS_YELLOW,"SPECIAL THANKS"
		csline 148,CS_WHITE,"AEROSOL"
		csline 156,CS_WHITE,"GOLD LIGHTNING"
		csline2 164,CS_WHITE,"ICLOUDIUS (S3 STYLE SURF SPRITES)","           SONIC RETRO           "
		csline 180,CS_WHITE,"SPRITER'S RESOURCE"
		csline 200,CS_YELLOW,"AND MOST IMPORTANTLY"
		csline 208,CS_WHITE,"YOU, THE PLAYER!"
		dc.b 0
		even

; =============== S U B R O U T I N E =======================================
; The splash screen: it fades in with its sound, stays while that plays, and fades out as it
; ends. A button goes straight to the fade out. Only when the console is switched on

SP_BLACK_FRAMES =	21
SP_FADE_FRAMES =	22
SP_FRAMES =		205			; from the start of the sound to the fade out
SP_SETS =		$200			; in the Z80's memory: 16 sets of 16 steps
SP_CHOSEN =		$300			; and which each 32 samples use
SP_BLOCKS =		1050
SP_STACK =		$1F00

DCRSDK_SplashScreen:
		bsr.w	CS_Begin
		lea	(ArtKos_Splash).l,a0
		bsr.w	CS_Picture
		lea	(VDP_control_port).l,a6
		move.w	#$8C81,(a6)			; not in shadow
		move.w	#$40-1,(Palette_fade_info).w
		jsr	(Pal_FillBlack).l

		move.l	#PCM_SplashSteps,d1
		move.w	#SP_BLOCKS,d2
		moveq	#0,d3
		bsr.w	DCRSDK_LoadSound
		move.w	(VDP_reg_1_command).w,d0
		ori.b	#$40,d0
		move.w	d0,(a6)
		moveq	#0,d6				; a button was pressed
		moveq	#-1,d7				; what was held before
		moveq	#SP_BLACK_FRAMES-1,d5

.black:
		bsr.s	SP_Frame
		dbf	d5,.black
		move.w	#$100,(Z80_reset).l
		moveq	#0,d5

.show:
		tst.b	d6
		bne.s	.over
		bsr.s	SP_Frame
		cmpi.w	#SP_FADE_FRAMES,d5
		bhs.s	.shown
		jsr	(Pal_FromBlack).l

.shown:
		addq.w	#1,d5
		cmpi.w	#SP_FRAMES,d5
		blo.s	.show

.over:
		stopZ80
		st	(Z80_RAM+zSplashStop).l
		startZ80
		move.w	#$40-1,(Palette_fade_info).w
		moveq	#SP_FADE_FRAMES-1,d5

.out:
		bsr.s	SP_Frame
		jsr	(Pal_ToBlack).l
		dbf	d5,.out
		bsr.s	SP_Frame
		stopZ80					; the driver's own start does not wait for it
		jmp	(SndDrvInit).l
; End of function DCRSDK_SplashScreen

; =============== S U B R O U T I N E =======================================
; Waits for the next frame and sends the palette. The Z80 reading the cartridge can spoil
; what is read from a controller, so that is read until it comes the same twice

SP_Frame:
		move.w	(a6),d0
		btst	#3,d0
		bne.s	SP_Frame

.wait:
		move.w	(a6),d0
		btst	#3,d0
		beq.s	.wait
		move.l	#vdpComm($0000,CRAM,WRITE),(a6)
		lea	(Normal_palette).w,a0
		moveq	#bytesToLcnt($80),d0

.palette:
		move.l	(a0)+,VDP_data_port-VDP_control_port(a6)
		dbf	d0,.palette
		lea	(HW_Port_1_Data).l,a0
		bsr.s	.pad
		move.b	d0,d2
		lea	(HW_Port_2_Data).l,a0
		bsr.s	.pad
		or.b	d2,d0
		move.b	d0,d1
		not.b	d7
		and.b	d7,d0
		or.b	d0,d6
		move.b	d1,d7
		rts
; ---------------------------------------------------------------------------
; d0 = A, B, C and Start of the controller at a0

.pad:
		bsr.s	.read
		move.b	d0,d1
		bsr.s	.read
		cmp.b	d0,d1
		bne.s	.pad
		rts

.read:
		move.b	#$40,(a0)
		nop
		nop
		nop
		move.b	(a0),d3				; B and C
		move.b	#0,(a0)
		nop
		nop
		nop
		move.b	(a0),d0				; A and Start
		move.b	#$40,(a0)
		not.b	d0
		not.b	d3
		andi.b	#$30,d0
		andi.b	#$30,d3
		add.b	d0,d0
		add.b	d0,d0
		or.b	d3,d0
		rts
; End of function SP_Frame

; =============== S U B R O U T I N E =======================================
; Puts the player in the sound driver's place, with the sound at d1, d2 times 32 samples long.
; It starts when Z80_reset is let go. SndDrvInit brings the driver back.
; d3 = 0: 16 kHz, or 1: 22 kHz

DCRSDK_LoadSound:
		stopZ80
		move.b	#$9F,(PSG_input).l		; the driver may have had these playing
		move.b	#$BF,(PSG_input).l
		move.b	#$DF,(PSG_input).l
		move.b	#$FF,(PSG_input).l
		lea	SP_Player(pc),a0
		lea	(Z80_RAM).l,a1
		move.w	#SP_Player_End-SP_Player-1,d0

.player:
		move.b	(a0)+,(a1)+
		dbf	d0,.player
		move.b	d3,(Z80_RAM+zSplashFast+1).l
		movea.l	d1,a0
		move.w	d1,d0
		ori.w	#$8000,d0			; where it is in its bank
		move.b	d0,(Z80_RAM+zSplashPlace).l	; low byte first
		lsr.w	#8,d0
		move.b	d0,(Z80_RAM+zSplashPlace+1).l
		add.l	d1,d1
		swap	d1				; the bank
		move.b	d1,(Z80_RAM+zSplashBank).l
		lsr.w	#8,d1
		move.b	d1,(Z80_RAM+zSplashBank+1).l
		moveq	#0,d0
		move.w	d2,d0
		lsl.l	#4,d0
		adda.l	d0,a0				; the sets are after the steps
		lea	(Z80_RAM+SP_SETS).l,a1
		move.w	#SP_CHOSEN-SP_SETS-1,d0

.sets:
		move.b	(a0)+,(a1)+
		dbf	d0,.sets
		lsr.w	#1,d2
		subq.w	#1,d2

.chosen:
		move.b	(a0)+,d1			; two in a byte
		move.b	d1,d0
		andi.b	#$F0,d0
		move.b	d0,(a1)+
		lsl.b	#4,d1
		move.b	d1,(a1)+
		dbf	d2,.chosen
		move.b	#$FF,(a1)+			; the end
		move.w	#0,(Z80_reset).l
		startZ80
		rts
; End of function DCRSDK_LoadSound

; ---------------------------------------------------------------------------
; The player. 16077 samples a second, and what is halfway between two after each, so there is
; a write every 112 cycles. What each part takes is counted; reading the cartridge takes about
; 3 more. hl = the steps, d = the sets' page, c = the last sample, b = this one, hl' = the
; sets chosen. The steps start on a multiple of 16: a new set is due when l is at one.
SP_Player:
		save
		cpu z80
		phase 0

		di
		ld	sp,SP_STACK
		ld	hl,4000h
		ld	(hl),2Bh			; channel 6 plays samples
		inc	l
		ld	(hl),80h
		ld	b,20
.settle:	djnz	.settle
		ld	hl,4002h
		ld	(hl),0B6h			; on both sides
		inc	l
		ld	(hl),0C0h
		ld	b,20
.settle2:	djnz	.settle2
		ld	hl,4000h
		ld	(hl),2Ah
		ld	hl,6000h			; the cartridge's bank, a bit at a time
		ld	de,(zSplashBank)
		ld	b,9
.bank:		ld	(hl),e
		srl	d
		rr	e
		djnz	.bank
		exx
		ld	hl,SP_CHOSEN
		ld	a,(hl)
		inc	hl
		exx
		ld	(zSplashSet1+1),a
		ld	(zSplashSet2+1),a
		ld	hl,(zSplashPlace)
		ld	d,SP_SETS>>8
		ld	b,80h
zSplashFast:	ld	a,0
		or	a
		jp	nz,zFastLoop

zSplashLoop:
		ld	c,b				; 4	the first of the two in a byte
		ld	a,(hl)				; 7, and about 3 for the console to give the cartridge up
		ld	(zSplashByte+1),a		; 13	so it is only asked for once
		rrca					; 16
		rrca
		rrca
		rrca
		and	0Fh				; 7
zSplashSet1:	or	0				; 7	the set
		ld	e,a				; 4
		ld	a,(de)				; 7
		add	a,c				; 4
		ld	b,a				; 4
		add	a,c				; 4
		rra					; 4	halfway
		nop					; 4
		ld	(4001h),a			; 13	and 10 for the jump here

		ld	a,(zSplashStop)			; 13
		or	a				; 4
		jr	nz,zSplashEnd			; 7
		ex	(sp),hl				; 38
		ex	(sp),hl
		nop					; 32
		nop
		nop
		nop
		nop
		nop
		nop
		nop
		ld	a,b				; 4
		ld	(4001h),a			; 13

		ld	c,b				; 4	the second
zSplashByte:	ld	a,0				; 7
		and	0Fh				; 7
zSplashSet2:	or	0				; 7
		ld	e,a				; 4
		ld	a,(de)				; 7
		add	a,c				; 4
		ld	b,a				; 4
		add	a,c				; 4
		rra					; 4
		ex	(sp),hl				; 38
		ex	(sp),hl
		nop					; 8
		nop
		ld	(4001h),a			; 13

		inc	hl				; 6
		ld	a,l				; 4
		and	0Fh				; 7
		jr	nz,zSplashSame			; 7, or 12
		exx					; 4	a set for the next 32
		ld	a,(hl)				; 7
		inc	hl				; 6
		exx					; 4
		ld	(zSplashSet1+1),a		; 13
		ld	(zSplashSet2+1),a		; 13
		inc	a				; 4
		jr	z,zSplashEnd			; 7
		nop					; 12
		nop
		nop
		ld	a,b				; 4
		ld	(4001h),a			; 13
		jp	zSplashLoop			; 10

zSplashSame:
		ex	(sp),hl				; 38
		ex	(sp),hl
		nop					; 28
		nop
		nop
		nop
		nop
		nop
		nop
		ld	a,b				; 4
		ld	(4001h),a			; 13
		jp	zSplashLoop			; 10

; The end, or a button: from where it is to silence, without a click
zSplashEnd:
		ld	a,b
		cp	80h
		jr	z,$
		jr	c,.up
		dec	b
		dec	b
.up:		inc	b
		ld	a,b
		ld	(4001h),a
		ld	c,8
.delay:		dec	c
		jr	nz,.delay
		jr	zSplashEnd
zSplashStop:	db 0
zSplashPlace:	dw 0					; the sound, in its bank
zSplashBank:	dw 0

; 22 kHz: a write every 162 cycles, and nothing between two samples. c = the byte with two
zFastLoop:
		ld	c,(hl)				; 7, and about 3
		ld	a,c				; 4	the first
		rrca					; 16
		rrca
		rrca
		rrca
		and	0Fh				; 7
zFastSet1:	or	0				; 7	the set
		ld	e,a				; 4
		ld	a,(de)				; 7
		add	a,b				; 4
		ld	b,a				; 4
		ld	(4001h),a			; 13

		ld	a,c				; 4	the second
		and	0Fh				; 7
zFastSet2:	or	0				; 7
		ld	e,a				; 4
		ld	a,(de)				; 7
		add	a,b				; 4
		ld	b,a				; 4
		inc	hl				; 6
		ld	a,l				; 4
		and	0Fh				; 7
		jr	nz,.same			; 7, or 12
		exx					; 4	a set for the next 32
		ld	a,(hl)				; 7
		inc	hl				; 6
		exx					; 4
		ld	(zFastSet1+1),a			; 13
		ld	(zFastSet2+1),a			; 13
		inc	a				; 4
		jp	z,zSplashEnd			; 10
		jr	$+2				; 23	(only to wait)
		ld	a,0
		nop
.second:	ld	a,b				; 4
		ld	(4001h),a			; 13

		ld	a,(zSplashStop)			; 13
		or	a				; 4
		jp	nz,zSplashEnd			; 10
		ex	(sp),hl				; 38
		ex	(sp),hl
		nop					; 8
		nop
		jp	zFastLoop			; 10

.same:		ex	(sp),hl				; 38
		ex	(sp),hl
		ld	a,0				; 7
		jr	$+2				; 24
		jr	$+2
		jp	.second				; 10

		dephase
		restore
		padding off
SP_Player_End:
	if SP_Player_End-SP_Player > SP_SETS
		fatal "The player must end before the sets"
	endif
		even

; =============== S U B R O U T I N E =======================================
; ENDING has been chosen on the level select: with all 14 Emeralds, the screen for them is
; due after it each time

DCRSDK_EndingPicked:
		andi.b	#~CHEATS_SCREEN_MASK&$FF,(DCRSDK_options+OPT_CHEATS_UNLOCKED).w

; As the ending starts, or for Knuckles his staff roll: with all 14 Emeralds, the screen for
; them is due after it, once, or each time it is the level select's CREDITS.
; OPT_CHEATS_UNLOCKED has that as well

DCRSDK_EndingStarts:
		tst.b	(DCRSDK_select_start).w
		beq.s	.game
		andi.b	#~CHEATS_SCREEN_MASK&$FF,(DCRSDK_options+OPT_CHEATS_UNLOCKED).w

.game:
		tst.b	(DCRSDK_options+OPT_EDITION).w
		beq.s	.done
		cmpi.b	#7,(Chaos_emerald_count).w
		blo.s	.done
		cmpi.b	#7,(Super_emerald_count).w
		blo.s	.done
		cmpi.b	#CHEATS_SCREEN_DUE,(DCRSDK_options+OPT_CHEATS_UNLOCKED).w
		bhs.s	.done
		addq.b	#CHEATS_SCREEN_DUE,(DCRSDK_options+OPT_CHEATS_UNLOCKED).w
		jmp	(DCRSDK_SaveOptions).l
; ---------------------------------------------------------------------------

.done:
		rts
; End of function DCRSDK_EndingStarts

; =============== S U B R O U T I N E =======================================
; Before the title: shows it if it is due, and unlocks the cheats

AE_HOLD_FRAMES =	10*60
AE_SKIP_AFTER =		60			; Start ends it from here on
AE_COLUMNS =		36			; the results' letters, each 16 dots down
AE_Letters =		RAM_start
AE_Line =		RAM_start+$6000
AE_LINE_COLUMNS =	44

DCRSDK_AllEmeralds:
		tst.b	(DCRSDK_options+OPT_EDITION).w
		beq.s	DCRSDK_EndingStarts.done
		move.b	(DCRSDK_options+OPT_CHEATS_UNLOCKED).w,d0
		andi.b	#CHEATS_SCREEN_MASK,d0
		cmpi.b	#CHEATS_SCREEN_DUE,d0
		bne.s	DCRSDK_EndingStarts.done
		moveq	#signextendB(cmd_FadeOut),d0
		jsr	(Play_Music).l
		jsr	(Pal_FadeToBlack).l
		bsr.w	CS_Begin

		lea	(ArtKosM_SSResults).l,a0
		lea	(AE_Letters).l,a1
		move.w	(a0)+,d7
		movea.l	a0,a3

.module:
		movem.l	d7/a3,-(sp)
		jsr	(Kos_Decomp).l
		movem.l	(sp)+,d7/a3
		move.l	a3,d0
		sub.l	a0,d0
		andi.w	#$F,d0
		adda.w	d0,a0
		subi.w	#$1000,d7
		bhi.s	.module

; colour 15 would shade, not draw: it is 3 here
		lea	(AE_Letters).l,a1
		move.w	#AE_COLUMNS*16-1,d0

.colours:
		move.l	(a1),d1
		move.l	d1,d2
		lsr.l	#2,d2
		and.l	d1,d2
		lsr.l	#1,d2
		andi.l	#$11111111,d2
		lsl.l	#2,d2
		eor.l	d2,d1
		add.l	d2,d2
		eor.l	d2,d1
		move.l	d1,(a1)+
		dbf	d0,.colours
		lea	(ArtKos_Letters).l,a0		; those it has not, after them
		jsr	(Kos_Decomp).l

		lea	AE_Text(pc),a0
		lea	(Sprite_table).w,a1
		moveq	#0,d6
		move.w	#make_art_tile(CS_TEXT_TILE,3,1),d7
		move.l	#vdpComm(tiles_to_bytes(CS_TEXT_TILE),VRAM,WRITE),(VDP_control_port).l

.line:
		move.b	(a0)+,d0
		beq.s	.drawn
		bsr.s	AE_DrawLine
		bra.s	.line

.drawn:
		clr.b	-5(a1)
		lea	(ArtKos_AllEmeralds).l,a0
		bsr.w	CS_Picture
		lea	(Pal_Results).l,a0
		lea	(Target_palette_line_4).w,a1
		move.w	1*2(a0),1*2(a1)
		move.l	12*2(a0),12*2(a1)
		move.w	15*2(a0),3*2(a1)

		move.b	#CHEATS_SCREEN_SEEN+1,(DCRSDK_options+OPT_CHEATS_UNLOCKED).w	; and they are unlocked
		jsr	(DCRSDK_SaveOptions).l
		clr.w	(Current_zone_and_act).w	; still the ending's, where fades start from white
		bsr.w	CS_FadeIn
		moveq	#signextendB(sfx_Perfect),d0
		jsr	(Play_SFX).l
		moveq	#0,d5

.wait:
		bsr.w	CS_Frame
		cmpi.w	#AE_SKIP_AFTER,d5
		blo.s	.hold
		andi.b	#button_start_mask,d0
		bne.s	.over

.hold:
		addq.w	#1,d5
		cmpi.w	#AE_HOLD_FRAMES,d5
		blo.s	.wait

.over:
		jmp	(Pal_FadeToBlack).l
; End of function DCRSDK_AllEmeralds

; =============== S U B R O U T I N E =======================================
; The line at a0, whose height is d0, in the middle, as sprites 32 across to a1

AE_DrawLine:
		moveq	#0,d5
		move.b	d0,d5
		addi.w	#$80,d5				; y
		lea	(AE_Line).l,a2
		move.w	#bytesToLcnt(AE_LINE_COLUMNS*$40),d0

.clear:
		clr.l	(a2)+
		dbf	d0,.clear
		movea.l	a0,a2
		lea	AE_LetterTable(pc),a3
		move.w	#320,d1

.width:
		moveq	#0,d0
		move.b	(a2)+,d0
		bmi.s	.measured
		add.w	d0,d0
		moveq	#0,d2
		move.b	1(a3,d0.w),d2
		sub.w	d2,d1
		bra.s	.width

.measured:
		lsr.w	#1,d1				; x
		move.w	d1,d4
		lsr.w	#3,d4				; the first column

.letter:
		moveq	#0,d0
		move.b	(a0)+,d0
		bmi.s	.drawn
		add.w	d0,d0
		bsr.s	AE_DrawLetter
		moveq	#0,d2
		move.b	1(a3,d0.w),d2
		add.w	d2,d1
		bra.s	.letter

.drawn:
		subq.w	#1,d1
		lsr.w	#3,d1				; the last
		lea	(AE_Line).l,a2
		move.w	d4,d0
		lsl.w	#6,d0
		adda.w	d0,a2

.sprite:
		move.w	d5,(a1)+
		move.b	#$D,(a1)+			; 4x2 tiles
		addq.w	#1,d6
		move.b	d6,(a1)+
		move.w	d7,(a1)+
		move.w	d4,d0
		lsl.w	#3,d0
		addi.w	#$80,d0
		move.w	d0,(a1)+
		addq.w	#8,d7
		moveq	#bytesToLcnt(8*$20),d0

.tiles:
		move.l	(a2)+,(VDP_data_port).l
		dbf	d0,.tiles
		addq.w	#4,d4
		cmp.w	d1,d4
		bls.s	.sprite
		rts
; End of function AE_DrawLine

; =============== S U B R O U T I N E =======================================
; The letter whose place in the table is d0, at d1 dots across the line

AE_DrawLetter:
		movem.l	d0-d6/a0-a2,-(sp)
		moveq	#0,d2
		move.b	(a3,d0.w),d2
		bmi.s	.space
		lsl.w	#6,d2
		lea	(AE_Letters).l,a0
		adda.w	d2,a0
		moveq	#0,d3
		move.b	1(a3,d0.w),d3
		addq.w	#7,d3
		lsr.w	#3,d3				; columns
		subq.w	#1,d3
		lea	(AE_Line).l,a1
		move.w	d1,d2
		andi.w	#$FFF8,d2
		lsl.w	#3,d2
		adda.w	d2,a1
		andi.w	#7,d1
		lsl.w	#2,d1				; bits to the right
		moveq	#32,d2
		sub.w	d1,d2

.column:
		moveq	#16-1,d4

.row:
		move.l	(a0)+,d5
		move.l	d5,d6
		lsr.l	d1,d5
		or.l	d5,(a1)
		lsl.l	d2,d6				; none of it at 32
		or.l	d6,$40(a1)
		addq.w	#4,a1
		dbf	d4,.row
		dbf	d3,.column

.space:
		movem.l	(sp)+,d0-d6/a0-a2
		rts
; End of function AE_DrawLetter

; ---------------------------------------------------------------------------
; Where each letter starts, in columns, and how many dots it is across
aeletter macro char,column,width
		charset char,(*-AE_LetterTable)/2
		dc.b column, width
	endm

		save
		codepage ALLEMERALDS
AE_LetterTable:
		aeletter ' ',-1,8
		aeletter 'A',0,16
		aeletter 'B',2,16
		aeletter 'C',4,16
		aeletter 'D',6,16
		aeletter 'E',8,16
		aeletter 'G',10,16
		aeletter 'H',12,16
		aeletter 'I',14,8
		aeletter 'L',15,16
		aeletter 'M',17,16
		aeletter 'N',19,16
		aeletter 'O',21,16
		aeletter '0',21,16
		aeletter 'P',23,16
		aeletter 'R',25,16
		aeletter 'S',27,16
		aeletter 'T',29,16
		aeletter 'U',31,16
		aeletter 'W',33,24
		aeletter 'F',AE_COLUMNS,16		; and those made for it
		aeletter 'K',AE_COLUMNS+2,16
		aeletter 'Y',AE_COLUMNS+4,16
		aeletter 'V',AE_COLUMNS+6,16
		aeletter 39,AE_COLUMNS+8,8		; '
		aeletter '1',AE_COLUMNS+9,10
		aeletter '%',AE_COLUMNS+11,22

AE_Text:
		dc.b 21, "CONGRATULATIONS", -1
		dc.b 51, "YOU'VE COMPLETED", -1
		dc.b 70, "100% OF THE GAME", -1
		dc.b 100, "THE SECRET", -1
		dc.b 119, "CHEAT MENU IS", -1
		dc.b 138, "NOW UNLOCKED", -1
		dc.b 168, "PLEASE VISIT THE", -1
		dc.b 187, "OPTIONS SCREEN", -1
		dc.b 0
		restore
		even

ArtKos_Credits:
		binclude "DCRSDK/Credits.kos"
		even
