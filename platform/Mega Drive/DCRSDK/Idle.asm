; ===========================================================================
; DCRSDK Edition: IDLE ANIMATIONS, and Super Sonic's spikes as he stands
;
; 68000 version of src/dcrsdk_idle.c. Sonic falls asleep, with Map_Sonic's frames $BF
; to $C2, which the game never shows. Amy looks about, then stands hand to cheek.
; Super Sonic's spikes rise and fall, with SUPER SONIC SPRITES on FIXED or ORIGINS.
;
; The game's own animation runs underneath untouched; only the picture is changed.
; ===========================================================================

IDLE_ANIM =		5			; waiting
FLUME_ANIM =		$1B			; the water slides
FLUME_HURT =		$8D			; the game's frame for them and for being hurt
FLUME_ORIGINS =		$D1			; Origins' Super picture for the slides only
IDLE_ROUND =		318			; frames of the game's own animation, which then repeats
IDLE_HEAVY_EYES =	47*60			; when he starts to tire
IDLE_LAST_TAPS =	52			; of the taps before his last look round
IDLE_LAST_ROUND_FROM =	2000
IDLE_TAP =		12
IDLE_POINT =		126
IDLE_AMY_STAND =	240
IDLE_AMY_TAPS =		16*52
IDLE_AMY_CHEEK =	512
IDLE_AMY_FRAME =	281			; in Amy_Art, her first idle picture

; =============== S U B R O U T I N E =======================================
; After the game's own step of Sonic's animation. a0 = the object. Trashes d0-d3/a1.

DCRSDK_Idle:
		cmpa.w	#Player_1,a0
		bne.w	.done
		tst.w	(Competition_mode).w
		bne.w	.done
		cmpi.b	#FLUME_ANIM,anim(a0)
		bne.s	.notflume
		cmpi.b	#FLUME_HURT,mapping_frame(a0)
		beq.s	.flume
		cmpi.b	#FLUME_ORIGINS,mapping_frame(a0)
		bne.s	.notflume

.flume:
		move.b	#FLUME_HURT,mapping_frame(a0)
		tst.b	(Super_Sonic_Knux_flag).w
		beq.s	.notflume
		tst.b	(DCRSDK_amy).w
		bne.s	.notflume
		cmpi.b	#2,(DCRSDK_options+OPT_SUPER_SPRITES).w
		bne.s	.notflume
		move.b	#FLUME_ORIGINS,mapping_frame(a0)

.notflume:
		cmpi.b	#IDLE_ANIM,anim(a0)
		beq.s	.waiting
		clr.w	(DCRSDK_idle_clock).w
		rts
; ---------------------------------------------------------------------------

.waiting:
		move.w	(DCRSDK_idle_clock).w,d1
		tst.b	(Ctrl_1_locked).w
		beq.s	.unlocked
		tst.w	d1				; a cutscene, or the title card: he has not begun to wait
		beq.s	.unlocked
		moveq	#0,d0
		move.w	(DCRSDK_idle_lead).w,d0
		add.w	d1,d0
		divu.w	#IDLE_ROUND,d0
		swap	d0
		move.w	d0,(DCRSDK_idle_lead).w
		moveq	#0,d1

.unlocked:
		move.w	d1,d0				; d1 = how long he has waited
		addq.w	#1,d0
		cmpi.w	#60000,d0
		blo.s	.clock
		subi.w	#90*IDLE_AMY_CHEEK,d0		; whole rounds of Amy's, and Sonic still asleep

.clock:
		move.w	d0,(DCRSDK_idle_clock).w
		tst.b	(DCRSDK_amy).w			; hers is chosen in DCRSDK_AmyPLC
		bne.w	.done
		tst.b	(Super_Sonic_Knux_flag).w
		beq.s	.sonic

		tst.b	(DCRSDK_options+OPT_SUPER_SPRITES).w
		beq.w	.done
		move.l	mappings(a0),d0
		cmpi.l	#Map_SuperSonic,d0
		beq.s	.spikes
		cmpi.l	#Map_SuperSonicFixed,d0
		beq.s	.spikes
		cmpi.l	#Map_OriginsSuper,d0
		bne.w	.done

.spikes:
		move.w	(Level_frame_counter).w,d0
		lsr.w	#3,d0
		andi.w	#3,d0
		move.b	.spikeframes(pc,d0.w),mapping_frame(a0)
		rts
; ---------------------------------------------------------------------------
.spikeframes:
		dc.b $BA, $BB, $BC, $BB
; ---------------------------------------------------------------------------

.sonic:
		cmpi.l	#Map_Sonic,mappings(a0)
		bne.s	.done
		tst.b	(DCRSDK_options+OPT_IDLE_ANIMATIONS).w
		beq.s	.done
		codeon	CODE_SONIC_SPINS_STANDING
		bne.s	.done
		cmpi.w	#IDLE_LAST_ROUND_FROM-IDLE_ROUND,d1
		blo.s	.done

; d2 = when the last round of the game's own animation begins
		moveq	#0,d2
		move.w	(DCRSDK_idle_lead).w,d2
		addi.w	#IDLE_LAST_ROUND_FROM+IDLE_ROUND-1,d2
		divu.w	#IDLE_ROUND,d2
		mulu.w	#IDLE_ROUND,d2
		sub.w	(DCRSDK_idle_lead).w,d2
		sub.w	d2,d1
		blo.s	.done
; He taps for as long as is left before his eyes get heavy, in whole taps
		moveq	#0,d3
		move.w	#IDLE_HEAVY_EYES-IDLE_LAST_TAPS-IDLE_POINT+IDLE_TAP-1,d3
		sub.w	d2,d3
		divu.w	#IDLE_TAP,d3
		mulu.w	#IDLE_TAP,d3
		sub.w	d3,d1
		bhs.s	.tapped
		add.w	d3,d1
		ext.l	d1
		divu.w	#IDLE_TAP,d1
		andi.b	#1,d1
		addi.b	#$BD,d1
		move.b	d1,mapping_frame(a0)
		rts
; ---------------------------------------------------------------------------

.tapped:
		lea	DCRSDK_IdleSleep(pc),a1
		bsr.s	DCRSDK_IdlePicture
		move.b	d0,mapping_frame(a0)

.done:
		rts
; End of function DCRSDK_Idle

; =============== S U B R O U T I N E =======================================
; d0 = the picture at time d1 in the list at a1: pairs of a picture and its frames.
; The last, for 0 frames, stays.

DCRSDK_IdlePicture:
		moveq	#0,d0
		move.b	1(a1),d0
		beq.s	.found
		cmp.w	d0,d1
		blo.s	.found
		sub.w	d0,d1
		addq.w	#2,a1
		bra.s	DCRSDK_IdlePicture

.found:
		moveq	#0,d0
		move.b	(a1),d0
		rts
; End of function DCRSDK_IdlePicture

; =============== S U B R O U T I N E =======================================
; In DCRSDK_AmyPLC: d0 = her idle picture and N clear, or N set for none. a2 = Amy.
; Trashes d1/a1.

DCRSDK_AmyIdle:
		moveq	#-1,d0
		tst.b	(DCRSDK_options+OPT_IDLE_ANIMATIONS).w
		beq.s	.done
		move.w	(DCRSDK_idle_clock).w,d1
		beq.s	.done
		cmpi.b	#IDLE_ANIM,anim(a2)
		bne.s	.done
		tst.b	object_control(a2)
		bne.s	.done
		btst	#Status_InAir,status(a2)
		bne.s	.done
		tst.b	(Super_Sonic_Knux_flag).w
		bne.s	.done
		subq.w	#1,d1
		moveq	#0,d0				; standing
		subi.w	#IDLE_AMY_STAND,d1
		blo.s	.found
		cmpi.w	#IDLE_AMY_TAPS,d1
		bhs.s	.turn
		lea	DCRSDK_IdleAmyTaps(pc),a1
		moveq	#0,d0
		move.w	d1,d0
		divu.w	#52,d0
		swap	d0
		move.w	d0,d1
		bra.s	DCRSDK_IdlePicture
; ---------------------------------------------------------------------------

.turn:
		subi.w	#IDLE_AMY_TAPS,d1
		lea	DCRSDK_IdleAmyTurn(pc),a1
		cmpi.w	#16+10+10,d1
		blo.s	DCRSDK_IdlePicture
		subi.w	#16+10+10,d1
		andi.w	#IDLE_AMY_CHEEK-1,d1
		lea	DCRSDK_IdleAmyCheek(pc),a1
		lsr.w	#3,d1				; 8 frames each
		moveq	#0,d0
		move.b	(a1,d1.w),d0

.found:
.done:
		tst.w	d0
		rts
; End of function DCRSDK_AmyIdle

; ---------------------------------------------------------------------------
; A last look round and a point, then his eyes get heavy

DCRSDK_IdleSleep:
		dc.b $AD, 36, $AE, 36, $AF, 6, $D9, 36, $AF, 12
		dc.b $BD, 12, $BE, 12, $BD, 14, $BE, 14
		dc.b $BF, 16, $C0, 16, $BF, 18, $C0, 18, $BF, 20, $C0, 20
		dc.b $BF, 22, $C0, 22, $BF, 24, $C0, 24, $BF, 26, $C0, 26
		dc.b $C1, 24, $C2, 0

; Pictures of Amy_IDLE_MAP: 0 stands, 1-3 tap, 4-5 turn, 6-8 face us, 9-12 hand to cheek
DCRSDK_IdleAmyTaps:
		dc.b 1, 16, 2, 10, 3, 16, 2, 0
DCRSDK_IdleAmyTurn:
		dc.b 1, 16, 4, 10, 5, 0

idlecheek macro
		dc.b 6, 7, 8, 9, 10, 11, 12, 11
		rept 3
		dc.b 10, 9, 10, 11, 12, 11
		endm
		dc.b 9, 8, 7
    endm

DCRSDK_IdleAmyCheek:
		idlecheek
		idlecheek
		dc.b 6, 7, 8, 9, 8, 7
		even
