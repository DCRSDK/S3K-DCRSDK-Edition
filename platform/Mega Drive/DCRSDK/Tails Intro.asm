; ===========================================================================
; DCRSDK Edition: Tails' opening in Angel Island, when he plays alone
;
; 68000 version of src/dcrsdk_intro_tails.c, after Sonic Origins. The original starts
; him after the beach. With EXPANDED INTROS he gets Sonic's opening layout and this
; object, which flies the Tornado in, lands it on the beach and brakes into the jungle,
; where Tails jumps out and runs on into the level.
;
; The Tornado is the original's, which follows its parent; this is that parent, an
; invisible point where Sonic would stand, placed on the screen. The scenery scrolls by
; moving Tails, who is hidden until he jumps out.
; ===========================================================================

; Variables, in place of Sonic's afterimage's
	phase Intro_history
Tails_intro_speed		ds.w 1		; the scroll's, 8.8
Tails_intro_fraction		ds.w 1		; 256ths of a pixel not scrolled yet
Tails_intro_landed_X		ds.w 1
Tails_intro_view_X		ds.w 1		; as it was last frame
Tails_intro_min_X		ds.w 1		; the camera's limits to go back to
Tails_intro_min_Y		ds.w 1
Tails_intro_flags		ds.b 1
				ds.b 1
	dephase
TAILS_FLAG_ON_GROUND =		0
TAILS_FLAG_RELEASED =		1
TAILS_FLAG_PLAYING =		2		; until the title card
TAILS_FLAG_TORNADO_GONE =	3

TORNADO_X =			$60-48		; 48 further left than in Sonic's
TORNADO_Y =			$30
TORNADO_SEA =			$E918+$E64	; how far along the sea it starts
TORNADO_FLY_IN_SPEED =		$800
TORNADO_SEA_SPEED =		$C00
TORNADO_BRAKING =		14
TORNADO_DESCEND_VIEW =		$3D8		; the view's x for each thing
TORNADO_BRAKE_VIEW =		$9C0
TORNADO_SAND_VIEW =		$A00
TORNADO_SAND_END_VIEW =		$C80
TORNADO_CLIMB_VIEW =		$B60
TORNADO_CLIMB_END_VIEW =	$DF0
TORNADO_DESCEND_FRAMES =	54
TORNADO_DRIFT_SPEED =		(48<<8)/84
TORNADO_BEACH_Y =		$118
TORNADO_JUNGLE_Y =		$F8

TAILS_JUMP_OUT_SPEED =		$29C		; when the scroll is this slow
TAILS_JUMP_SPEED =		-$680
TAILS_RUN_SPEED =		$600
TAILS_RELEASE_X =		$13D0		; a little past his usual start
TAILS_CARD_X =			TAILS_RELEASE_X-(6*(TAILS_RUN_SPEED>>8))
TAILS_REAL_GROUND_X =		$1290		; the jungle before it is only scenery
TAILS_REAL_GROUND_Y =		$41F

; =============== S U B R O U T I N E =======================================
; In place of cmpi.w #2,(Player_mode).w where Angel Island picks its layout: Tails
; counts as Sonic if he is to have his opening. Keeps every register.

DCRSDK_IntroMode:
		movem.l	d0,-(sp)
		move.w	(Player_mode).w,d0
		cmpi.w	#2,d0
		bne.s	.compare
		tst.b	(DCRSDK_options+OPT_EXPANDED_INTROS).w
		beq.s	.compare
		tst.w	(Current_zone_and_act).w
		bne.s	.compare
		tst.b	(Last_star_post_hit).w
		bne.s	.compare
		tst.w	(Competition_mode).w
		bne.s	.compare
		tst.w	(Demo_mode_flag).w
		bne.s	.compare
		moveq	#0,d0

.compare:
		cmpi.w	#2,d0
		movem.l	(sp)+,d0			; keeps the flags
		rts
; End of function DCRSDK_IntroMode

; ---------------------------------------------------------------------------

Obj_DCRSDKTailsIntro:
		moveq	#0,d0
		move.b	routine(a0),d0
		move.w	.index(pc,d0.w),d1
		jmp	.index(pc,d1.w)
; ---------------------------------------------------------------------------
.index:
		dc.w TailsIntro_Start-.index
		dc.w TailsIntro_Launch-.index
		dc.w TailsIntro_FlyIn-.index
		dc.w TailsIntro_Sea-.index
		dc.w TailsIntro_Descend-.index
		dc.w TailsIntro_Taxi-.index
		dc.w TailsIntro_Run-.index
; ---------------------------------------------------------------------------

TailsIntro_Start:
		addq.b	#2,routine(a0)
		bset	#INTRO_FLAG_ON,(Intro_flags).w
		bset	#TAILS_FLAG_PLAYING,(Tails_intro_flags).w
		move.w	#TORNADO_FLY_IN_SPEED,(Tails_intro_speed).w
		move.w	#TORNADO_X,x_pos(a0)
		move.w	#TORNADO_Y,y_pos(a0)
		move.w	#TORNADO_SEA,(Events_fg_1).w
		lea	(Player_1).w,a1
		clr.b	mapping_frame(a1)
		move.b	#$53,object_control(a1)
		bra.w	TailsIntro_Scroll
; ---------------------------------------------------------------------------

TailsIntro_Launch:
		jsr	(loc_6751A).l			; the original's, which makes the Tornado
		move.b	#4,routine(a0)
		bra.w	TailsIntro_Scroll
; ---------------------------------------------------------------------------

TailsIntro_FlyIn:
		subi.w	#$18,y_vel(a0)
		beq.s	.level
		jsr	(MoveSprite2).l
		bra.w	TailsIntro_Scroll
; ---------------------------------------------------------------------------

.level:
		addq.b	#2,routine(a0)
		clr.w	x_vel(a0)
		jsr	(Swing_Setup1).l
		move.w	#TORNADO_SEA_SPEED,(Tails_intro_speed).w
		bra.w	TailsIntro_Scroll
; ---------------------------------------------------------------------------

TailsIntro_Sea:
		jsr	(Swing_UpAndDown).l
		jsr	(MoveSprite2).l
		cmpi.w	#TORNADO_DESCEND_VIEW,(Camera_X_pos).w
		blt.w	TailsIntro_Scroll
		addq.b	#2,routine(a0)
		moveq	#0,d0
		move.w	#TORNADO_BEACH_Y,d0
		sub.w	y_pos(a0),d0
		lsl.l	#8,d0
		divu.w	#TORNADO_DESCEND_FRAMES,d0
		move.w	d0,y_vel(a0)
		move.w	#TORNADO_DRIFT_SPEED,x_vel(a0)
		clr.w	x_pos+2(a0)
		clr.w	y_pos+2(a0)
		move.w	x_pos(a0),d0
		addi.w	#48,d0
		move.w	d0,(Tails_intro_landed_X).w
		bra.w	TailsIntro_Scroll
; ---------------------------------------------------------------------------

TailsIntro_Descend:
		bsr.w	TailsIntro_Drift
		cmpi.w	#TORNADO_BEACH_Y,y_pos(a0)
		bhs.s	.landed
		cmpi.w	#TORNADO_BRAKE_VIEW,(Camera_X_pos).w
		blo.w	TailsIntro_Scroll

.landed:
		addq.b	#2,routine(a0)
		move.w	#TORNADO_BEACH_Y,y_pos(a0)
		clr.w	y_vel(a0)
		bra.w	TailsIntro_Scroll
; ---------------------------------------------------------------------------

TailsIntro_Taxi:
		bsr.w	TailsIntro_Drift
		move.w	(Camera_X_pos).w,d4
		moveq	#0,d0				; it climbs behind the bushes
		move.w	d4,d0
		subi.w	#TORNADO_CLIMB_VIEW,d0
		bls.s	.beach
		cmpi.w	#TORNADO_CLIMB_END_VIEW-TORNADO_CLIMB_VIEW,d0
		bls.s	.climbing
		move.w	#TORNADO_CLIMB_END_VIEW-TORNADO_CLIMB_VIEW,d0

.climbing:
		mulu.w	#TORNADO_BEACH_Y-TORNADO_JUNGLE_Y,d0
		divu.w	#TORNADO_CLIMB_END_VIEW-TORNADO_CLIMB_VIEW,d0
		bra.s	.height
; ---------------------------------------------------------------------------

.beach:
		moveq	#0,d0

.height:
		neg.w	d0
		addi.w	#TORNADO_BEACH_Y,d0
		move.w	d0,y_pos(a0)

		tst.b	(DCRSDK_options+OPT_SAND_PUFFS).w
		beq.s	.nosand
		cmpi.w	#TORNADO_SAND_VIEW,d4
		blo.s	.nosand
		cmpi.w	#TORNADO_SAND_END_VIEW,d4
		bhs.s	.nosand
		moveq	#-16,d5				; the main wheels
		moveq	#$4C,d6
		bsr.w	DCRSDK_SandPuff

.nosand:
		cmpi.w	#TORNADO_BRAKE_VIEW,(Camera_X_pos).w
		blo.w	TailsIntro_Scroll
		bsr.w	TailsIntro_Brake
		cmpi.w	#TAILS_JUMP_OUT_SPEED,(Tails_intro_speed).w
		bhi.w	TailsIntro_Scroll

; Tails comes out of the cockpit. The camera follows him from here, but not back left or
; up with the jump.
		addq.b	#2,routine(a0)
		lea	(Player_1).w,a1
		move.w	(Camera_X_pos).w,d0
		move.w	(Camera_Y_pos).w,d1
		move.w	d0,(Tails_intro_view_X).w
		move.w	(Camera_min_X_pos).w,(Tails_intro_min_X).w
		move.w	(Camera_min_Y_pos).w,(Tails_intro_min_Y).w
		move.w	d0,(Camera_min_X_pos).w
		move.w	d1,(Camera_min_Y_pos).w
		add.w	x_pos(a0),d0
		subi.w	#128+34,d0
		move.w	d0,x_pos(a1)
		add.w	y_pos(a0),d1
		subi.w	#128-24,d1
		move.w	d1,y_pos(a1)
		clr.w	x_pos+2(a1)
		clr.w	y_pos+2(a1)
		move.w	#TAILS_RUN_SPEED,x_vel(a1)
		move.w	#TAILS_JUMP_SPEED,y_vel(a1)
		move.w	#TAILS_RUN_SPEED,ground_vel(a1)
		clr.b	angle(a1)
		move.b	#2,anim(a1)
		move.b	#(1<<Status_InAir)|(1<<Status_Roll),status(a1)
		move.b	#$81,object_control(a1)		; drawn, but moved here
		st	(Ctrl_1_locked).w
		clr.w	(Ctrl_1_logical).w
		moveq	#signextendB(sfx_Jump),d0
		jsr	(Play_SFX).l

		lea	.cockpit(pc),a2			; the seat without him
		move.l	#ArtUnc_TornadoCockpit,d1
		moveq	#3-1,d4

.seat:
		move.l	d1,-(sp)
		move.w	(a2)+,d2
		moveq	#tiles_to_bytes(2)/2,d3
		jsr	(Add_To_DMA_Queue).l
		move.l	(sp)+,d1
		addi.l	#tiles_to_bytes(2),d1
		dbf	d4,.seat

		moveq	#PLCID_07,d0			; his lives icon. The opening loads Sonic's
		tst.b	(Graphics_flags).w
		bmi.s	.icon
		moveq	#PLCID_52,d0

.icon:
		jmp	(Load_PLC).l
; ---------------------------------------------------------------------------
.cockpit:
		dc.w tiles_to_bytes(ArtTile_AIZIntroPlane+26), tiles_to_bytes(ArtTile_AIZIntroPlane+30), tiles_to_bytes(ArtTile_AIZIntroPlane+34)
; ---------------------------------------------------------------------------
; The Tornado rolls to a stop, left behind as the camera follows Tails

TailsIntro_Run:
		bsr.w	TailsIntro_Brake
		bsr.w	TailsIntro_Pixels
		move.w	(Camera_X_pos).w,d0
		sub.w	d0,d1
		add.w	(Tails_intro_view_X).w,d1
		add.w	d1,x_pos(a0)
		move.w	d0,(Tails_intro_view_X).w

		btst	#TAILS_FLAG_RELEASED,(Tails_intro_flags).w
		bne.s	.released
		move.l	a0,-(sp)
		lea	(Player_1).w,a0
		bsr.w	TailsIntro_Steer
		movea.l	(sp)+,a0
		cmpi.w	#TAILS_CARD_X,(Player_1+x_pos).w
		blo.s	.released
		bclr	#TAILS_FLAG_PLAYING,(Tails_intro_flags).w
		beq.s	.released
		clr.b	(Ctrl_1_locked).w
		move.w	(Tails_intro_min_X).w,(Camera_min_X_pos).w
		move.w	(Tails_intro_min_Y).w,(Camera_min_Y_pos).w
		clr.b	(Palette_cycle_counters).w
		jsr	(AfterBoss_Cleanup).l
		bsr.w	DCRSDK_IntroCard

.released:
		tst.w	x_pos(a0)
		bpl.s	.done
		bset	#TAILS_FLAG_TORNADO_GONE,(Tails_intro_flags).w
		bne.s	.gone
		move.w	a0,d2
		bsr.w	TailsIntro_DeleteChildren

.gone:
		btst	#TAILS_FLAG_RELEASED,(Tails_intro_flags).w
		beq.s	.done
		jmp	(Delete_Current_Sprite).l
; ---------------------------------------------------------------------------

.done:
		rts

; =============== S U B R O U T I N E =======================================
; Play starts: the title card, the HUD and the timer.

DCRSDK_IntroCard:
		jsr	(AllocateObject).l
		bne.s	.nocard
		move.l	#Obj_TitleCard,(a1)

.nocard:
		move.b	#$91,(Level_started_flag).w
		move.b	#$80,(Update_HUD_timer).w
		clr.l	(Timer).w
		move.b	#1,(Update_HUD_life_count).w
		rts
; End of function DCRSDK_IntroCard

; =============== S U B R O U T I N E =======================================
; a0 = Tails, jumping, then running along behind the leaves to where the ground is real.

TailsIntro_Steer:
		btst	#TAILS_FLAG_ON_GROUND,(Tails_intro_flags).w
		bne.s	.running
		jsr	(MoveSprite).l
		move.w	#TAILS_RUN_SPEED,ground_vel(a0)
		clr.b	angle(a0)
		tst.w	y_vel(a0)
		ble.s	.done
		cmpi.w	#TAILS_REAL_GROUND_Y,y_pos(a0)
		blo.s	.done
		move.w	#TAILS_REAL_GROUND_Y,y_pos(a0)
		clr.w	y_vel(a0)
		move.b	#1,anim(a0)
		clr.b	status(a0)
		bset	#TAILS_FLAG_ON_GROUND,(Tails_intro_flags).w

.done:
		rts
; ---------------------------------------------------------------------------

.running:
		jsr	(MoveSprite2).l
		cmpi.w	#TAILS_REAL_GROUND_X,x_pos(a0)
		blo.s	.done
		jsr	(ObjCheckFloorDist).l
		cmpi.w	#-16,d1
		ble.s	.nofloor
		cmpi.w	#16,d1
		bge.s	.nofloor
		add.w	d1,y_pos(a0)

.nofloor:
		cmpi.w	#TAILS_RELEASE_X,x_pos(a0)
		blo.s	.done
		clr.b	object_control(a0)
		bset	#TAILS_FLAG_RELEASED,(Tails_intro_flags).w
		rts
; End of function TailsIntro_Steer

; =============== S U B R O U T I N E =======================================
; Deletes every object whose parent is d2, and theirs. Trashes d0-d2 and a1-a2.

TailsIntro_DeleteChildren:
		lea	(Dynamic_object_RAM).w,a2

.object:
		tst.l	(a2)
		beq.s	.next
		cmp.w	parent3(a2),d2
		bne.s	.next
		movem.l	d2/a2,-(sp)
		move.w	a2,d2
		bsr.s	TailsIntro_DeleteChildren
		movem.l	(sp)+,d2/a2
		movem.l	d2/a2,-(sp)
		movea.l	a2,a1
		jsr	(Delete_Referenced_Sprite).l
		movem.l	(sp)+,d2/a2

.next:
		lea	object_size(a2),a2
		cmpa.w	#Dynamic_object_RAM_end,a2
		blo.s	.object
		rts
; End of function TailsIntro_DeleteChildren

; =============== S U B R O U T I N E =======================================

TailsIntro_Brake:
		subi.w	#TORNADO_BRAKING,(Tails_intro_speed).w
		bhi.s	.done
		clr.w	(Tails_intro_speed).w

.done:
		rts
; End of function TailsIntro_Brake

; =============== S U B R O U T I N E =======================================
; d1 = the whole pixels to scroll this frame

TailsIntro_Pixels:
		move.w	(Tails_intro_fraction).w,d1
		add.w	(Tails_intro_speed).w,d1
		clr.w	(Tails_intro_fraction).w
		move.b	d1,(Tails_intro_fraction+1).w
		lsr.w	#8,d1
		rts
; End of function TailsIntro_Pixels

; =============== S U B R O U T I N E =======================================
; As sub_67A08 does for Sonic's

TailsIntro_Scroll:
		bsr.s	TailsIntro_Pixels
		tst.w	(Events_fg_1).w
		bpl.s	.ground
		add.w	d1,(Events_fg_1).w
		rts
; ---------------------------------------------------------------------------

.ground:
		add.w	d1,(Player_1+x_pos).w
		rts
; End of function TailsIntro_Scroll

; =============== S U B R O U T I N E =======================================
; The Tornado drifts right as it lands, to where Sonic's is

TailsIntro_Drift:
		jsr	(MoveSprite2).l
		move.w	(Tails_intro_landed_X).w,d0
		cmp.w	x_pos(a0),d0
		bhs.s	.done
		move.w	d0,x_pos(a0)

.done:
		rts
; End of function TailsIntro_Drift

ArtUnc_TornadoCockpit:
		binclude "DCRSDK/Tornado Cockpit.unc"
		even
