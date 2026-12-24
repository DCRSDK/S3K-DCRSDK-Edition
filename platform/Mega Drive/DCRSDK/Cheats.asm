; ===========================================================================
; DCRSDK Edition: the CHEATS page's own cheats
;
; 68000 version of src/dcrsdk_cheats.c. The unlocks are in Title Menu.asm. INVINCIBLE,
; INFINITE LIVES, INFINITE SHIELD and 15 CONTINUES are a few lines where the game does
; these things: search sonic3k.asm for their OPT_ names. None of the rest run in the
; title screen's demos or in competition.
; ===========================================================================

ENDLESS_HYPER =		2			; an OPT_ENDLESS_EMERALD value
FULL_AIR =		30
SHOES_TIME =		(20*60)/8		; as the monitor gives them

; =============== S U B R O U T I N E =======================================
; Z clear when cheats work.

DCRSDK_CheatsRun:
		tst.w	(Competition_mode).w
		bne.s	.no
		tst.w	(Demo_mode_flag).w
		bne.s	.no
		moveq	#1,d0
		rts
; ---------------------------------------------------------------------------

.no:
		moveq	#0,d0
		rts
; End of function DCRSDK_CheatsRun

; =============== S U B R O U T I N E =======================================
; Each time a level loads, after a save has set its own emeralds. 1 to 7 are Chaos
; Emeralds. From 8 the seven are grey, as Hidden Palace turns them, and each one past 7
; is a Super Emerald.

DCRSDK_CheatsLevelStart:
		bsr.s	DCRSDK_CheatsRun
		beq.s	.done
		moveq	#0,d0
		move.b	(DCRSDK_options+OPT_CHAOS_EMERALDS).w,d0
		beq.s	.done
		moveq	#1,d1				; what the first ones are
		moveq	#0,d2				; and the rest
		moveq	#0,d3				; Super Emeralds
		sf	(Emeralds_converted_flag).w
		cmpi.w	#7,d0
		bls.s	.chaos
		move.w	d0,d3
		subq.w	#7,d3
		moveq	#7,d0
		moveq	#3,d1
		moveq	#2,d2
		st	(Emeralds_converted_flag).w

.chaos:
		move.b	d0,(Chaos_emerald_count).w
		move.b	d3,(Super_emerald_count).w
		tst.w	d3
		beq.s	.first
		move.w	d3,d0

.first:
		lea	(Collected_emeralds_array).w,a1
		moveq	#7-1,d3

.emerald:
		subq.w	#1,d0
		bpl.s	.set
		move.b	d2,d1

.set:
		move.b	d1,(a1)+
		dbf	d3,.emerald

.done:
		rts
; End of function DCRSDK_CheatsLevelStart

; =============== S U B R O U T I N E =======================================
; Every frame of a level, after the objects.

DCRSDK_CheatsFrame:
		bsr.s	DCRSDK_CheatsRun
		beq.w	.done
		tst.b	(Level_started_flag).w
		beq.s	.done
		lea	(Player_1).w,a0
		tst.b	(DCRSDK_options+OPT_NEVER_DROWN).w
		beq.s	.air
		move.b	#FULL_AIR,air_left(a0)

.air:
		tst.b	(DCRSDK_shield_given).w
		bne.s	.shield
		st	(DCRSDK_shield_given).w
		moveq	#0,d0
		move.b	(DCRSDK_options+OPT_START_SHIELD).w,d0
		beq.s	.shield
		bsr.w	DCRSDK_GiveShield

.shield:
		bsr.s	DCRSDK_EndlessPower

		tst.b	(DCRSDK_options+OPT_SPEED_SHOES).w
		beq.s	.done
		move.b	#SHOES_TIME,speed_shoes_timer(a0)
		btst	#Status_SpeedShoes,status_secondary(a0)
		bne.s	.done
		tst.b	(Super_Sonic_Knux_flag).w	; these have speeds of their own
		bne.s	.done
		tst.b	(Super_Tails_flag).w
		bne.s	.done
		btst	#Status_Underwater,status(a0)
		bne.s	.done
		bset	#Status_SpeedShoes,status_secondary(a0)
		lea	(Max_speed).w,a1
		cmpi.w	#2,(Player_mode).w
		bne.s	.speed
		lea	(Max_speed_P2).w,a1

.speed:
		move.w	#$C00,(a1)+
		move.w	#$18,(a1)+
		move.w	#$80,(a1)
		moveq	#8,d0
		jmp	(Change_Music_Tempo).l
; ---------------------------------------------------------------------------

.done:
		rts
; End of function DCRSDK_CheatsFrame

; =============== S U B R O U T I N E =======================================
; ENDLESS EMERALD POWER: once a0 = the player can move, turn him Super or Hyper by the
; game's own code. Super ends with each act, so this starts it again in the next. Its
; rings are left alone in SonicKnux_SuperHyper.

DCRSDK_EndlessPower:
		tst.b	(DCRSDK_options+OPT_ENDLESS_EMERALD).w
		beq.s	.done
		tst.b	(Update_HUD_timer).w
		beq.s	.done
		cmpi.b	#2,routine(a0)
		bne.s	.done
		tst.b	object_control(a0)
		bne.s	.done
		tst.b	(Super_Sonic_Knux_flag).w
		bne.s	.done
		tst.b	(Super_Tails_flag).w
		bne.s	.done
		tst.w	(Debug_placement_mode).w
		bne.s	.done
		move.l	a0,-(sp)
		cmpi.w	#2,(Player_mode).w
		beq.s	.tails
		lea	(Max_speed).w,a4
		bhi.s	.knuckles
		jsr	(Sonic_Transform).l
		bra.s	.end
; ---------------------------------------------------------------------------

.knuckles:
		jsr	(Knux_Transform).l
		bra.s	.end
; ---------------------------------------------------------------------------

.tails:
		lea	(Max_speed_P2).w,a4
		jsr	(Tails_Transform).l

.end:
		movea.l	(sp)+,a0

.done:
		rts
; End of function DCRSDK_EndlessPower

; =============== S U B R O U T I N E =======================================
; SHIELD GENERATOR, each frame of the pause: Up for the next shield and Down for the one
; before.

DCRSDK_PauseShield:
		tst.b	(DCRSDK_options+OPT_SHIELD_GENERATOR).w
		beq.s	.done
		moveq	#button_up_mask|button_down_mask,d2
		and.b	(Ctrl_1_pressed).w,d2
		beq.s	.done
		bsr.w	DCRSDK_CheatsRun
		beq.s	.done
		moveq	#0,d0				; the shield there is now
		move.b	(Player_1+status_secondary).w,d1
		btst	#Status_FireShield,d1
		beq.s	.notfire
		moveq	#1,d0

.notfire:
		btst	#Status_BublShield,d1
		beq.s	.notbubble
		moveq	#2,d0

.notbubble:
		btst	#Status_LtngShield,d1
		beq.s	.notlightning
		moveq	#3,d0

.notlightning:
		addq.w	#1,d0
		btst	#button_up,d2
		bne.s	.give
		subq.w	#2,d0

.give:
		andi.w	#3,d0
		move.w	d0,-(sp)
		bsr.s	DCRSDK_GiveShield
		move.w	(sp)+,d0
		beq.s	.done
		move.b	.sounds-1(pc,d0.w),d0
		jmp	(Play_SFX).l
; ---------------------------------------------------------------------------

.done:
		rts
; ---------------------------------------------------------------------------
.sounds:
		dc.b sfx_FireShield, sfx_BubbleShield, sfx_LightningShield
		even
; End of function DCRSDK_PauseShield

; =============== S U B R O U T I N E =======================================
; Gives player 1 shield d0: none, flame, bubble or lightning, as START SHIELD has them.
; With none the shield's object turns back into the Insta-Shield by itself. Trashes d0
; and a1.

DCRSDK_GiveShield:
		andi.b	#$8E,(Player_1+status_secondary).w
		tst.w	d0
		beq.s	.done
		subq.w	#1,d0
		move.b	.status(pc,d0.w),d1
		or.b	d1,(Player_1+status_secondary).w
		lsl.w	#2,d0
		move.l	.objects(pc,d0.w),(Shield).w
		move.w	#Player_1,(Shield+parent).w

.done:
		rts
; ---------------------------------------------------------------------------
.objects:
		dc.l Obj_FireShield, Obj_BubbleShield, Obj_LightningShield
.status:
		dc.b (1<<Status_Shield)|(1<<Status_FireShield)
		dc.b (1<<Status_Shield)|(1<<Status_BublShield)
		dc.b (1<<Status_Shield)|(1<<Status_LtngShield)
		even
; End of function DCRSDK_GiveShield
