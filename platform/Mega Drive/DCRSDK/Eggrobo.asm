; ===========================================================================
; DCRSDK Edition: ORIGINS EGGROBO and the EGG ROBO HEAD fix
;
; 68000 version of src/eggrobo.c and part of src/dcrsdk_bugfixes.c. DCRSDK_eggrobo is
; the one Eggrobo on the screen: a head in a machine, or him in Flying Battery act 2.
; Each pose is loaded as it shows, over the original's art. That and the ship's art
; come through the Nemesis queue, which may finish after it, so while the queue is busy
; it is loaded again. The original's own head only needs that once.
; ===========================================================================

EGGROBO_LOAD =	$FF				; in DCRSDK_eggrobo_shown

; =============== S U B R O U T I N E =======================================
; a0 = a head that has just become Eggrobo's, or his ship asking for the head's art
; again. Z set for the original to load its own.

DCRSDK_EggRoboHead:
		move.b	#EGGROBO_LOAD,(DCRSDK_eggrobo_shown).w
		cmpi.l	#Map_EggRoboHead,mappings(a0)
		bne.s	.loaded
		move.w	a0,(DCRSDK_eggrobo).w
		tst.b	(DCRSDK_options+OPT_EGGROBO_ART).w
		beq.s	.original
		move.l	#Map_OriginsEggHead,mappings(a0)
		cmpi.l	#Obj_FBZRobotnikHead,(a0)
		bne.s	.loaded
		move.l	#Map_OriginsEggFBZHead,mappings(a0)

.loaded:
		tst.b	(DCRSDK_options+OPT_EGGROBO_ART).w
		rts
; ---------------------------------------------------------------------------

.original:
		moveq	#0,d0
		rts
; End of function DCRSDK_EggRoboHead

; =============== S U B R O U T I N E =======================================
; a0 = Eggrobo on foot, with the original's mappings.

DCRSDK_EggRoboBody:
		tst.b	(DCRSDK_options+OPT_EGGROBO_ART).w
		beq.s	.done
		move.w	a0,(DCRSDK_eggrobo).w
		move.b	#EGGROBO_LOAD,(DCRSDK_eggrobo_shown).w
		cmpi.l	#Map_EggRoboStand,mappings(a0)
		bne.s	.run
		move.l	#Map_OriginsEggStand,mappings(a0)

.done:
		rts
; ---------------------------------------------------------------------------

.run:
		move.l	#Map_OriginsEggRun,mappings(a0)
		rts
; End of function DCRSDK_EggRoboBody

; =============== S U B R O U T I N E =======================================
; Every frame of a level, after the objects.

DCRSDK_EggRoboFrame:
		move.w	(DCRSDK_eggrobo).w,d0
		beq.s	.done
		movea.w	d0,a0
		move.l	mappings(a0),d1
		cmpi.l	#Map_EggRoboHead,d1
		beq.s	.original
		moveq	#0,d2
		cmpi.l	#Map_OriginsEggHead,d1
		beq.s	.origins
		moveq	#4,d2
		cmpi.l	#Map_OriginsEggFBZHead,d1
		beq.s	.origins
		moveq	#8,d2
		cmpi.l	#Map_OriginsEggStand,d1
		beq.s	.origins
		moveq	#$C,d2
		cmpi.l	#Map_OriginsEggRun,d1
		beq.s	.origins
		clr.w	(DCRSDK_eggrobo).w		; he has gone

.done:
		rts
; ---------------------------------------------------------------------------

.original:
		tst.b	(DCRSDK_options+OPT_FIX_EGGROBO_HEAD).w
		beq.s	.done
		tst.l	(Nem_decomp_queue).w
		bne.s	.busy
		tst.b	(DCRSDK_eggrobo_shown).w
		beq.s	.done
		tst.b	render_flags(a0)
		bpl.s	.done
		clr.b	(DCRSDK_eggrobo_shown).w
		bsr.s	.place
		lea	(ArtKosM_EggRoboHead).l,a1
		jmp	(Queue_Kos_Module).l
; ---------------------------------------------------------------------------

.busy:
		move.b	#EGGROBO_LOAD,(DCRSDK_eggrobo_shown).w
		rts
; ---------------------------------------------------------------------------

.origins:
		add.b	mapping_frame(a0),d2
		tst.l	(Nem_decomp_queue).w
		bne.s	.load
		cmp.b	(DCRSDK_eggrobo_shown).w,d2
		beq.s	.done

.load:
		move.b	d2,(DCRSDK_eggrobo_shown).w
		add.w	d2,d2
		add.w	d2,d2
		lea	Eggrobo_Poses(pc,d2.w),a1
		moveq	#0,d1
		move.w	(a1)+,d1
		lsl.l	#5,d1
		addi.l	#ArtUnc_OriginsEggrobo,d1
		move.w	(a1),d3
		bsr.s	.place
		jmp	(Add_To_DMA_Queue).l
; ---------------------------------------------------------------------------

.place:
		move.w	art_tile(a0),d2
		andi.w	#$7FF,d2
		lsl.w	#5,d2
		rts
; End of function DCRSDK_EggRoboFrame

		include "DCRSDK/Eggrobo Data.asm"
ArtUnc_OriginsEggrobo:
		binclude "DCRSDK/Eggrobo Origins.unc"
		even
