; ===========================================================================
; DCRSDK Edition: the settings, in RAM and SRAM
;
; DCRSDK_options holds one byte for each setting, indexed by its OPT_ number, so
; a feature's code tests it directly:
;
;		tst.b	(DCRSDK_options+OPT_DROP_DASH).w
;
; SRAM has two copies after the original game's data, which stays where it was,
; in the game's own format: an identifying word and a checksum at the end. Those
; two have no room in RAM, so the block is put together on the stack.
;
; Slots no setting uses hold $FF, and any value out of range is replaced by the
; default when loading. A setting added later therefore starts at its default
; with an existing save, as long as new settings go at the end of the list.
;
; Version 1.0 kept fewer settings, somewhere else. They are read from there when
; there are none in the new place yet.
; ===========================================================================

; SRAM has no room past DCRSDK_SAVED_SLOTS. The two settings after those are bits of OPT_EDITION's
; byte, which older saves have clear, for the default: bit 1 set is OPT_FIX_SUPER_COLOURS at
; HARDWARE, and bit 2 set is OPT_SUPER_BUTTON OFF.

DCRSDK_SAVE_ID =	'D2'		; change this only if the settings are renumbered

; =============== S U B R O U T I N E =======================================
; Called once at startup, after SRAM_Load.

DCRSDK_LoadOptions:
		lea	(SRAM_DCRSDK).l,a0
		lea	(SRAM_DCRSDK_backup).l,a1
		lea	-SRAM_DCRSDK_size(sp),sp
		movea.l	sp,a2
		moveq	#bytesToWcnt(SRAM_DCRSDK_size),d0
		move.w	#DCRSDK_SAVE_ID,d1
		jsr	(Get_From_SRAM).l
		beq.s	.loaded
		lea	(SRAM_DCRSDK_V10).l,a0
		lea	(SRAM_DCRSDK_V10_backup).l,a1
		movea.l	sp,a2
		moveq	#bytesToWcnt(SRAM_DCRSDK_V10_size),d0
		move.w	#DCRSDK_SAVE_ID,d1
		jsr	(Get_From_SRAM).l
		sne	d1				; if no copy is good, make every value out of range
		lea	SRAM_DCRSDK_V10_slots(sp),a0
		moveq	#bytesToWcnt(DCRSDK_SAVED_SLOTS-SRAM_DCRSDK_V10_slots),d0

.new:
		move.w	#$FFFF,(a0)+
		dbf	d0,.new

; ORIGINS SUPER SPRITES and the fix for the original ones are one setting now
		moveq	#2,d0
		tst.b	OPT_SUPER_SPRITES(sp)
		bne.s	.sprites
		move.b	OPT_SPIN_DASH(sp),d0

.sprites:
		move.b	d0,OPT_SUPER_SPRITES(sp)
		st	OPT_SPIN_DASH(sp)		; which has the fix's old place
		bra.s	.read

.loaded:
		moveq	#0,d1

.read:
		movea.l	sp,a0
		lea	(DCRSDK_options).w,a2
		moveq	#DCRSDK_SAVED_SLOTS-1,d0

.copy:
		move.b	(a0)+,d2
		or.b	d1,d2
		move.b	d2,(a2)+
		dbf	d0,.copy
		moveq	#1,d2
		moveq	#1,d3
		tst.b	d1
		bne.s	.fixed				; nothing was saved
		cmpi.b	#7,(DCRSDK_options+OPT_EDITION).w
		bhi.s	.fixed				; nor was this
		bclr	#2,(DCRSDK_options+OPT_EDITION).w
		beq.s	.button
		moveq	#0,d3

.button:
		bclr	#1,(DCRSDK_options+OPT_EDITION).w
		beq.s	.fixed
		moveq	#0,d2

.fixed:
		move.b	d2,(DCRSDK_options+OPT_FIX_SUPER_COLOURS).w
		move.b	d3,(DCRSDK_options+OPT_SUPER_BUTTON).w
		lea	SRAM_DCRSDK_size(sp),sp
; End of function DCRSDK_LoadOptions

; =============== S U B R O U T I N E =======================================
; Gives every setting that is out of range its default.

DCRSDK_CheckOptions:
		lea	(DCRSDK_options).w,a2
		moveq	#0,d0

.check:
		bsr.w	DCRSDK_GetOptionInfo
		move.b	(a2),d1
		cmp.b	(a1),d1
		blo.s	.good
		move.w	d0,d1
		lsl.w	#2,d1
		lea	DCRSDK_OptionInfo(pc),a1
		move.b	1(a1,d1.w),(a2)			; the default

.good:
		addq.w	#1,a2
		addq.w	#1,d0
		cmpi.w	#DCRSDK_OPTION_COUNT,d0
		blo.s	.check

.spare:
		cmpi.w	#DCRSDK_OPTION_SLOTS,d0
		bhs.s	.done
		st	(a2)+
		addq.w	#1,d0
		bra.s	.spare

.done:
		rts
; End of function DCRSDK_CheckOptions

; =============== S U B R O U T I N E =======================================
; Writes both SRAM copies. Interrupts are masked meanwhile, as SRAM hides part of
; the ROM, and are on afterwards.

DCRSDK_SaveOptions:
		movem.l	d0-d7/a0-a3/a6,-(sp)
		st	(SRAM_mask_interrupts_flag).w
		lea	-SRAM_DCRSDK_size(sp),sp
		movea.l	sp,a2
		lea	(DCRSDK_options).w,a0
		moveq	#bytesToWcnt(DCRSDK_SAVED_SLOTS),d0

.copy:
		move.w	(a0)+,(a2)+
		dbf	d0,.copy
		move.w	#DCRSDK_SAVE_ID,(a2)
		tst.b	(DCRSDK_options+OPT_FIX_SUPER_COLOURS).w
		bne.s	.fixed
		bset	#1,OPT_EDITION(sp)

.fixed:
		tst.b	(DCRSDK_options+OPT_SUPER_BUTTON).w
		bne.s	.button
		bset	#2,OPT_EDITION(sp)

.button:
		movea.l	sp,a2
		lea	(SRAM_DCRSDK).l,a0
		lea	(SRAM_DCRSDK_backup).l,a1
		moveq	#bytesToWcnt(SRAM_DCRSDK_size),d0
		jsr	(Write_SRAM).l
		lea	SRAM_DCRSDK_size(sp),sp
		movem.l	(sp)+,d0-d7/a0-a3/a6
		rts
; End of function DCRSDK_SaveOptions

; =============== S U B R O U T I N E =======================================
; a1 = setting d0's list of values: a byte for how many, then their names. Keeps
; every data register.

DCRSDK_GetOptionInfo:
		move.w	d0,-(sp)
		lsl.w	#2,d0
		lea	DCRSDK_OptionInfo(pc),a1
		move.w	2(a1,d0.w),d0
		adda.w	d0,a1
		move.w	(sp)+,d0
		rts
; End of function DCRSDK_GetOptionInfo

; =============== S U B R O U T I N E =======================================
; The menu calls this when setting d0 has become d1. The title screen turns the
; unlocks on (DCRSDK_TitleSetup); switching one off takes effect here. Each title
; screen brings its own music.

DCRSDK_OptionChanged:
		cmpi.w	#OPT_TITLE_SCREEN,d0
		bne.s	.nottitle
		move.b	.titlemusic(pc,d1.w),(DCRSDK_options+OPT_MUS_TITLE).w
		rts
; ---------------------------------------------------------------------------
.titlemusic:
		dc.b 0, 1, 0, 2, 1			; S&K, SONIC 3, BLUE SPHERE
		even
; ---------------------------------------------------------------------------

.nottitle:
		tst.b	d1
		bne.s	.done
		cmpi.w	#OPT_SOUND_TEST,d0
		bne.s	.notsoundtest
		clr.b	(Level_select_flag).w

.notsoundtest:
		cmpi.w	#OPT_DEBUG_MODE,d0
		bne.s	.notdebug
		clr.w	(Debug_cheat_flag).w

.notdebug:
		blo.s	.done				; relies on PAUSE CONTROLS following the other two
		cmpi.w	#OPT_PAUSE_CONTROLS,d0
		bhi.s	.done
		clr.b	(Slow_motion_flag).w		; all three turn this on

.done:
		rts
; End of function DCRSDK_OptionChanged
