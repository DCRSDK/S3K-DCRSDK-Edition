; ===========================================================================
; DCRSDK Edition: Sonic's sprites from Sonic Origins
;
; 68000 version of s3k_origins_load in src/peelout.c. Super and Hyper Sonic use the
; whole set, with SUPER SONIC SPRITES on ORIGINS. Normal Sonic only uses the
; peel-out's, at full speed, with the PEEL OUT option.
;
; The mappings and art are made by DCRSDK/tools/build_origins_md.py.
; ===========================================================================

ORIGINS_PEEL_FRAME =	251			; the peel-out's first frame in the DPLC
ORIGINS_PEEL_SPEED =	$A00

; =============== S U B R O U T I N E =======================================
; In place of the start of Sonic_Load_PLC. a2 = the object, d0 = its frame and d1 =
; clear if a script has chosen that frame, which is never the peel-out's. Z set if
; it has loaded the art, clear if the original code should. Trashes d1-d6 and a2.

DCRSDK_OriginsPLC:
		tst.w	(Competition_mode).w
		bne.w	.original
		move.l	mappings(a2),d2
		jsr	(DCRSDK_AmyPLC).l
		beq.w	.loaded
		cmpi.l	#Map_Sonic,d2
		beq.s	.sonic
		cmpi.l	#Map_SuperSonic,d2
		beq.s	.sonic
		cmpi.l	#Map_SuperSonicFixed,d2
		beq.s	.sonic
		cmpi.l	#Map_OriginsSuper,d2
		beq.s	.sonic
		cmpi.l	#Map_OriginsPeelOut,d2
		bne.w	.original

.sonic:
		tst.b	(Super_Sonic_Knux_flag).w
		beq.s	.notsuper
		cmpi.b	#1,(DCRSDK_options+OPT_SUPER_SPRITES).w
		bhi.s	.super
		move.l	#Map_SuperSonic,d3
		blo.s	.restore			; HARDWARE
		move.l	#Map_SuperSonicFixed,d3
		bra.s	.change
; ---------------------------------------------------------------------------

.super:
		move.l	#Map_OriginsSuper,mappings(a2)
		move.w	d0,d2
		bra.w	.load
; ---------------------------------------------------------------------------

.notsuper:
		move.l	#Map_Sonic,d3
		tst.b	d1
		beq.s	.restore
		tst.b	(DCRSDK_options+OPT_PEEL_OUT).w
		beq.s	.restore
		tst.w	(Demo_mode_flag).w
		bne.s	.restore
		cmpa.w	#Player_1,a2
		bne.s	.restore
		tst.b	object_control(a2)
		bne.s	.restore
		tst.b	anim(a2)
		bne.s	.restore
		moveq	#(1<<Status_InAir)|(1<<Status_Roll)|(1<<Status_Push),d1
		and.b	status(a2),d1
		bne.s	.restore
		move.b	anim_frame(a2),d4
		move.w	ground_vel(a2),d1
		bpl.s	.positive
		neg.w	d1

.positive:
		tst.b	(DCRSDK_peelout_active).w
		beq.s	.running
		move.b	(DCRSDK_peelout_clock).w,d4
		move.w	(DCRSDK_peelout_charge).w,d1
		cmpi.w	#ORIGINS_PEEL_SPEED,d1
		bhi.s	.peelout
		bra.s	.restore
; ---------------------------------------------------------------------------

.running:
		cmpi.w	#ORIGINS_PEEL_SPEED,d1
		bhs.s	.peelout

; Normal sprites. Leave the mappings alone unless this changed them.
.restore:
		cmpi.l	#Map_OriginsSuper,d2
		beq.s	.change
		cmpi.l	#Map_SuperSonicFixed,d2
		beq.s	.change
		cmpi.l	#Map_OriginsPeelOut,d2
		bne.s	.original

.change:
		move.l	d3,mappings(a2)

.original:
		clr.w	(DCRSDK_origins_shown).w
		moveq	#1,d1
		rts
; ---------------------------------------------------------------------------
; Four pictures for each of the four slopes the run has

.peelout:
		moveq	#3,d2
		and.w	d4,d2
		move.w	d0,d1
		subi.w	#$21,d1
		cmpi.w	#$10,d1
		bhs.s	.flat
		andi.w	#$C,d1
		add.w	d1,d2

.flat:
		move.l	#Map_OriginsPeelOut,mappings(a2)
		move.b	d2,mapping_frame(a2)
		addi.w	#ORIGINS_PEEL_FRAME,d2

.load:
		move.w	d2,d1
		addq.w	#1,d1				; so that 0 is none
		cmp.w	(DCRSDK_origins_shown).w,d1
		beq.s	.loaded
		move.w	d1,(DCRSDK_origins_shown).w
		st	(Player_prev_frame).w		; the original art is no longer there
		lsl.w	#2,d2
		lea	(DPLC_Origins).l,a2
		adda.w	d2,a2
		moveq	#0,d6
		move.w	2(a2),d3
		beq.s	.loaded
		bpl.s	.one
		move.b	d3,d6				; its tiles are in more than one place
		move.w	(a2),d3
		lea	(DPLC_Origins).l,a2
		adda.w	d3,a2

.one:
		move.w	#tiles_to_bytes(ArtTile_Player_1),d2

.run:
		moveq	#0,d1
		move.w	(a2)+,d1			; first tile, from Sonic's own
		lsl.l	#5,d1
		addi.l	#ArtUnc_Sonic,d1
		move.w	(a2)+,d3			; length in words
		movem.w	d2-d3,-(sp)
		jsr	(Add_To_DMA_Queue).l
		movem.w	(sp)+,d2-d3
		add.w	d3,d3
		add.w	d3,d2
		dbf	d6,.run

.loaded:
		moveq	#0,d1
		rts
; End of function DCRSDK_OriginsPLC

; =============== S U B R O U T I N E =======================================
; In SonicKnux_SuperHyper, as Super Sonic turns back. a0 = Sonic, Map_Sonic already set.
; An object holding him (Lava Reef 2's boulder, which stops the timer and so ends
; Super) skips this frame's Sonic_Load_PLC, which would leave the Origins or Amy
; tiles under Map_Sonic. The original's two sets share those frames, so it never
; shows there. Trashes d0-d6 and a1-a2.

DCRSDK_HeldPLC:
		tst.w	(DCRSDK_origins_shown).w
		beq.s	.return
		btst	#1,object_control(a0)
		beq.s	.return
		jmp	(Sonic_Load_PLC).l
; ---------------------------------------------------------------------------

.return:
		rts
; End of function DCRSDK_HeldPLC

Map_OriginsSuper:
		binclude "DCRSDK/Map Origins Super.bin"
		even
Map_OriginsPeelOut:
		binclude "DCRSDK/Map Origins Peel-out.bin"
		even
DPLC_Origins:
		include "DCRSDK/DPLC Origins.asm"
		align $20				; its tiles are counted from ArtUnc_Sonic, which is too
ArtUnc_Origins:
		binclude "DCRSDK/Origins Sonic.unc"
		even
