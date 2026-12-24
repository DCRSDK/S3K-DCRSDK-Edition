; ===========================================================================
; DCRSDK Edition: Sonic's opening in Angel Island
;
; 68000 versions of src/dcrsdk_intro_sonic.c, dcrsdk_openings.c and
; dcrsdk_sand_puff.c. The original object, Obj_AIZPlaneIntro, still does the flying,
; the view and the meeting with Knuckles. This one runs it each frame, then:
;   EXPANDED INTROS	Sonic Origins' timing, scroll speeds and sounds, the sand
;			puffs, Knuckles' fighting stance and Tails walking in
;   INTRO SONIC		Super or Hyper Sonic, with his afterimage
;   SKIPPABLE INTROS	DCRSDK_Opening
;
; The original's routines: 6 on the wing, 8 jumping off, $A falling behind, $C off
; screen, $E on Super Sonic, $16 Knuckles.
; ===========================================================================

; Variables, in the unused bytes after the object RAM. The conveyor belts' array,
; which is only used in Hydrocity, is among them. Loading a level clears them.
INTRO_HISTORY =		8			; positions kept for the afterimage
	phase Object_RAM_end
Intro_history			ds.l INTRO_HISTORY	; x, moving with the scenery, and y
Intro_history_next		ds.b 1
Intro_trail_clock		ds.b 1
Intro_scrolled			ds.w 1		; how far the scenery has moved
Intro_view_X			ds.w 1		; as they were last frame
Intro_foreground_X		ds.w 1
Intro_frame			ds.w 1		; frames since the start
Intro_correction		ds.w 1		; 256ths of a pixel not scrolled yet
Intro_hyper			ds.b 1
Intro_hyper_timer		ds.b 1
Intro_hyper_frame		ds.w 1
Intro_puff_clock		ds.b 1
Intro_flags			ds.b 1
Intro_stance			ds.b 1
Intro_card_wait			ds.b 1
	if *>Object_RAM_end+$34
		fatal "The opening's variables do not fit"
	endif
	dephase

INTRO_FLAG_ON =			0	; an opening is playing
INTRO_FLAG_DEBUG =		1	; and debug mode is held off for it
INTRO_FLAG_FLIPPED =		2	; Knuckles is turned round for his stance
INTRO_FLAG_WALKED_IN =		3	; Tails has walked in
INTRO_FLAG_WALKING =		4	; or is

; Origins' timing against the original's, in frames
ORIGINS_WAIT_TO_LAUNCH =	1	; the Tornado is coming in as the screen fades in
ORIGINS_ON_WING_SOONER =	11
ORIGINS_TRANSFORM_LATER =	17
ORIGINS_PAUSE_LONGER =		6
ORIGINS_TORNADO_LEAVES =	25	; before the end of that pause
ORIGINS_CARD_LATER =		8	; after Knuckles has run off
ORIGINS_SEA_HEAD_START =	$53E	; so that Knuckles comes at Origins' time

; The scroll's speed, by frame of the opening, 8.8
ORIGINS_SEA_SPEED =		$C00
ORIGINS_ROCKS_FROM =		420
ORIGINS_ROCKS_SPEED =		$1380
ORIGINS_BEACH_FROM =		498
ORIGINS_BEACH_SPEED =		$1000
ORIGINS_SLOWING_FROM =		633
ORIGINS_SLOWING_TO =		711
ORIGINS_SLOWING_START =		$F80
ORIGINS_SLOWING_END =		$B80

INTRO_BEACH_VIEW_START =	$A80
INTRO_BEACH_VIEW_END =		$C80
INTRO_PUFF_EVERY =		4	; frames
HYPER_PALETTE_DELAY =		4
HYPER_PALETTE_END =		$48

INTRO_STANCE_FRAME =		$D8	; Knuckles' Hidden Palace stance, 4 frames of 5
INTRO_TAILS_SPEED =		$1C0
INTRO_TAILS_LEFT =		$58	; where he starts, left of the screen
INTRO_TAILS_BEHIND =		$18	; and stops, behind Sonic

; ---------------------------------------------------------------------------

Obj_DCRSDKSonicIntro:
		move.w	d7,-(sp)			; Process_Sprites counts the objects in it
		bsr.s	.run
		move.w	(sp)+,d7
		rts
; ---------------------------------------------------------------------------

.run:
		move.b	routine(a0),d5			; d5 = the routine before
		lea	(Player_1+x_pos).w,a3		; a3 = what the scroll moves
		move.w	(Events_fg_1).w,d6
		bpl.s	.ground
		lea	(Events_fg_1).w,a3

.ground:
		move.w	(a3),d6				; d6 = where it was
		cmpi.b	#$E,d5
		blo.s	.original
		bsr.w	DCRSDK_Surfing
		bhs.w	DCRSDK_SurfFrame

.original:
		movem.l	d5-d6/a3,-(sp)
		jsr	(Obj_AIZPlaneIntro).l
		movem.l	(sp)+,d5-d6/a3
		move.b	routine(a0),d7			; d7 = and after
		tst.b	d5
		bne.s	.started
		bset	#INTRO_FLAG_ON,(Intro_flags).w

.started:
		tst.b	(DCRSDK_options+OPT_EXPANDED_INTROS).w
		beq.s	.timed
		bsr.w	DCRSDK_IntroTiming
		cmpi.b	#6,d5
		bne.s	.timed
		cmpi.b	#8,d7
		bne.s	.timed
		moveq	#signextendB(sfx_Jump),d0
		jsr	(Play_SFX).l

.timed:
		bsr.w	DCRSDK_Surfing
		blo.s	.notsurfing
		tst.b	d5
		bne.w	DCRSDK_SurfStaySonic
		tst.b	(DCRSDK_options+OPT_EXPANDED_INTROS).w
		beq.s	.done
		addi.w	#SURF_SEA_SHORTER,(Events_fg_1).w
		rts
; ---------------------------------------------------------------------------

.notsurfing:
		cmpi.b	#$A,d5
		bne.s	.transformed
		cmpi.b	#$C,d7
		bne.s	.transformed
		bsr.w	DCRSDK_IntroTransform

.transformed:
		cmpi.b	#$C,d7
		blo.s	.done
		beq.s	.super
		tst.b	(Super_Sonic_Knux_flag).w	; the original clears it at the hit
		beq.s	.notsuper

.super:
		tst.b	(Intro_hyper).w
		beq.s	.nothyper
		st	(Super_Sonic_Knux_flag).w
		bsr.w	DCRSDK_IntroHyperPalette
		bsr.w	DCRSDK_IntroRemember

.nothyper:
		cmpi.b	#$C,d7
		beq.s	.done
		tst.b	(DCRSDK_options+OPT_EXPANDED_INTROS).w
		beq.s	.done
		bsr.w	DCRSDK_IntroSand

.notsuper:
		tst.b	(DCRSDK_options+OPT_EXPANDED_INTROS).w
		beq.s	.done
		cmpi.b	#$16,d7
		blo.s	.done
		move.w	(_unkFAA4).w,d0			; Knuckles, once he is there
		beq.s	.done
		movea.w	d0,a1
		cmpi.l	#CutsceneKnux_AIZ1,(a1)
		bne.s	.done
		move.l	#Obj_DCRSDKIntroKnuckles,(a1)

.done:
		rts

; =============== S U B R O U T I N E =======================================
; Origins' timing. a0 = the opening, a3 = what it scrolls, d6 = where that was, d5
; and d7 = its routine before and after. Keeps d5 and d7.

DCRSDK_IntroTiming:
		tst.b	d5
		bne.s	.notstart
		move.w	#ORIGINS_WAIT_TO_LAUNCH,$2E(a0)
		addi.w	#ORIGINS_SEA_HEAD_START,(Events_fg_1).w
		rts
; ---------------------------------------------------------------------------

.notstart:
		addq.w	#1,(Intro_frame).w
		cmpi.b	#6,d5
		blo.s	.scrolled			; the Tornado is still flying in
		move.w	(a3),d1
		sub.w	d6,d1
		beq.s	.scrolled			; stopped, for the punch

		move.w	(Intro_frame).w,d2
		move.w	#ORIGINS_SEA_SPEED,d0
		cmpi.w	#ORIGINS_ROCKS_FROM,d2
		blo.s	.speed
		move.w	#ORIGINS_ROCKS_SPEED,d0
		cmpi.w	#ORIGINS_BEACH_FROM,d2
		blo.s	.speed
		move.w	#ORIGINS_BEACH_SPEED,d0
		subi.w	#ORIGINS_SLOWING_FROM,d2
		bmi.s	.speed
		move.w	#ORIGINS_SLOWING_END,d0
		cmpi.w	#ORIGINS_SLOWING_TO-ORIGINS_SLOWING_FROM,d2
		bhs.s	.speed
		mulu.w	#ORIGINS_SLOWING_START-ORIGINS_SLOWING_END,d2
		divu.w	#ORIGINS_SLOWING_TO-ORIGINS_SLOWING_FROM,d2
		move.w	#ORIGINS_SLOWING_START,d0
		sub.w	d2,d0

.speed:
		lsl.w	#8,d1
		sub.w	d1,d0
		add.w	(Intro_correction).w,d0
		move.w	d0,d1
		bpl.s	.positive
		addi.w	#$FF,d1				; round towards 0

.positive:
		asr.w	#8,d1
		add.w	d1,(a3)
		lsl.w	#8,d1
		sub.w	d1,d0
		move.w	d0,(Intro_correction).w

.scrolled:
		cmp.b	d5,d7
		beq.s	.same
		cmpi.b	#6,d7
		bne.s	.notwing
		subi.w	#ORIGINS_ON_WING_SOONER,$2E(a0)

.notwing:
		cmpi.b	#$C,d7
		bne.s	.notoffscreen
		addi.w	#ORIGINS_TRANSFORM_LATER,$3A(a0)

.notoffscreen:
		cmpi.b	#$10,d7
		bne.s	.done
		addi.w	#ORIGINS_PAUSE_LONGER,$3A(a0)

.same:
		cmpi.b	#$10,d7
		bne.s	.done
		cmpi.w	#ORIGINS_TORNADO_LEAVES,$3A(a0)
		bgt.s	.done
		bset	#2,$38(a0)			; the Tornado goes

.done:
		rts
; End of function DCRSDK_IntroTiming

; =============== S U B R O U T I N E =======================================
; Sonic is off the screen, and turns Super or Hyper. Keeps d5 and d7.

DCRSDK_IntroTransform:
		move.b	(DCRSDK_options+OPT_INTRO_SONIC).w,d0
		cmpi.b	#1,d0
		beq.s	.sound				; SUPER
		cmpi.b	#2,d0
		beq.s	.hyper				; HYPER
		cmpi.b	#7,(Super_emerald_count).w	; ORIGINS
		blo.s	.sound

.hyper:
		st	(Intro_hyper).w
		clr.b	(Intro_hyper_timer).w
		move.w	#HYPER_PALETTE_END-6,(Intro_hyper_frame).w
		clr.w	(Intro_scrolled).w
		move.w	(Camera_X_pos).w,(Intro_view_X).w
		move.w	(Events_fg_1).w,(Intro_foreground_X).w
		lea	(Intro_history).w,a1
		moveq	#INTRO_HISTORY-1,d0

.fill:
		move.w	x_pos(a0),(a1)+
		move.w	y_pos(a0),(a1)+
		dbf	d0,.fill
		jsr	(AllocateObject).l
		bne.s	.sound
		move.l	#Obj_DCRSDKIntroTrail,(a1)
		move.w	a0,parent(a1)

.sound:
		tst.b	(DCRSDK_options+OPT_EXPANDED_INTROS).w
		beq.s	.done
		moveq	#signextendB(sfx_SuperTransform),d0
		jmp	(Play_SFX).l

.done:
		rts
; End of function DCRSDK_IntroTransform

; =============== S U B R O U T I N E =======================================
; Hyper Sonic's colours. The original writes Super Sonic's on a timer of its own, so
; these go over them every frame.

DCRSDK_IntroHyperPalette:
		subq.b	#1,(Intro_hyper_timer).w
		bpl.s	.copy
		move.b	#HYPER_PALETTE_DELAY,(Intro_hyper_timer).w
		addq.w	#6,(Intro_hyper_frame).w
		cmpi.w	#HYPER_PALETTE_END,(Intro_hyper_frame).w
		blo.s	.copy
		clr.w	(Intro_hyper_frame).w

.copy:
		lea	(PalCycle_HyperSonic).l,a1
		adda.w	(Intro_hyper_frame).w,a1
		lea	(Normal_palette+4).w,a2
		move.l	(a1)+,(a2)+
		move.w	(a1),(a2)
		rts
; End of function DCRSDK_IntroHyperPalette

; =============== S U B R O U T I N E =======================================
; Sonic stays on the screen while the scenery moves, so his places are kept against
; the scenery.

DCRSDK_IntroRemember:
		move.w	(Camera_X_pos).w,d0
		sub.w	(Intro_view_X).w,d0
		add.w	(Events_fg_1).w,d0
		sub.w	(Intro_foreground_X).w,d0
		add.w	d0,(Intro_scrolled).w
		move.w	(Camera_X_pos).w,(Intro_view_X).w
		move.w	(Events_fg_1).w,(Intro_foreground_X).w
		moveq	#INTRO_HISTORY-1,d0
		and.b	(Intro_history_next).w,d0
		addq.b	#1,(Intro_history_next).w
		lsl.w	#2,d0
		lea	(Intro_history).w,a1
		adda.w	d0,a1
		move.w	x_pos(a0),d0
		add.w	(Intro_scrolled).w,d0
		move.w	d0,(a1)+
		move.w	y_pos(a0),(a1)
		rts
; End of function DCRSDK_IntroRemember

; ---------------------------------------------------------------------------
; Hyper Sonic as he is now, where he was 3 or 5 frames ago

Obj_DCRSDKIntroTrail:
		movea.w	parent(a0),a1
		cmpi.l	#Obj_DCRSDKSonicIntro,(a1)
		bne.s	.delete
		cmpi.b	#-1,(Super_Sonic_Knux_flag).w
		bne.s	.delete
		moveq	#3,d1
		bchg	#0,(Intro_trail_clock).w
		beq.s	.back
		moveq	#5,d1

.back:
		move.b	(Intro_history_next).w,d0
		sub.b	d1,d0
		andi.w	#INTRO_HISTORY-1,d0
		lsl.w	#2,d0
		lea	(Intro_history).w,a2
		adda.w	d0,a2
		move.w	(a2)+,d0
		sub.w	(Intro_scrolled).w,d0
		move.w	d0,x_pos(a0)
		move.w	(a2),y_pos(a0)
		move.l	mappings(a1),mappings(a0)
		move.w	art_tile(a1),art_tile(a0)
		move.w	priority(a1),priority(a0)
		move.b	mapping_frame(a1),mapping_frame(a0)
		move.b	render_flags(a1),render_flags(a0)
		move.b	#$40,width_pixels(a0)
		move.b	#$20,height_pixels(a0)
		jmp	(Draw_Sprite).l
; ---------------------------------------------------------------------------

.delete:
		jmp	(Delete_Current_Sprite).l

; =============== S U B R O U T I N E =======================================
; ORIGINS SAND PUFFS: one every few frames behind Sonic on the beach.

DCRSDK_IntroSand:
		tst.b	(DCRSDK_options+OPT_SAND_PUFFS).w
		beq.w	DCRSDK_SandPuffDone
		move.w	(Camera_X_pos).w,d0
		cmpi.w	#INTRO_BEACH_VIEW_START,d0
		blo.w	DCRSDK_SandPuffDone
		cmpi.w	#INTRO_BEACH_VIEW_END,d0
		bhs.w	DCRSDK_SandPuffDone
		moveq	#-8,d5
		moveq	#$14,d6

; Tails' opening comes in here. The puff starts d5 to the right of a0 and d6 below.
DCRSDK_SandPuff:
		moveq	#INTRO_PUFF_EVERY-1,d0
		and.b	(Intro_puff_clock).w,d0
		addq.b	#1,(Intro_puff_clock).w
		tst.b	d0
		bne.w	DCRSDK_SandPuffDone
		cmpi.b	#1,(Intro_puff_clock).w
		bne.s	.loaded

		; the first one: its art goes to four gaps that nothing uses here
		movem.l	d5-d6,-(sp)
		lea	DCRSDK_SandPuffArt(pc),a2
		moveq	#4-1,d4

.art:
		move.l	(a2)+,d1
		move.w	(a2)+,d2
		move.w	#tiles_to_bytes(16*2)/2,d3
		jsr	(Add_To_DMA_Queue).l
		dbf	d4,.art
		movem.l	(sp)+,d5-d6

.loaded:
		jsr	(AllocateObject).l
		bne.s	DCRSDK_SandPuffDone
		move.l	#Obj_DCRSDKSandPuff,(a1)
		move.l	#Map_DCRSDKSandPuff,mappings(a1)
		move.w	#$300,priority(a1)
		move.b	#16,width_pixels(a1)
		move.b	#32,height_pixels(a1)
		move.w	x_pos(a0),d0
		add.w	d5,d0
		move.w	d0,x_pos(a1)
		move.w	y_pos(a0),d0
		add.w	d6,d0
		move.w	d0,y_pos(a1)
		move.w	#make_art_tile($5B8,1,0),art_tile(a1)
		move.b	#3,$24(a1)
		move.w	(Camera_X_pos).w,$30(a1)
		move.w	(Events_fg_1).w,$32(a1)

DCRSDK_SandPuffDone:
		rts
; End of function DCRSDK_IntroSand

DCRSDK_SandPuffArt:
		dc.l ArtUnc_DCRSDKSandPuff
		dc.w tiles_to_bytes($5B8)
		dc.l ArtUnc_DCRSDKSandPuff+tiles_to_bytes(32)
		dc.w tiles_to_bytes($694)
		dc.l ArtUnc_DCRSDKSandPuff+tiles_to_bytes(64)
		dc.w tiles_to_bytes($79C)
		dc.l ArtUnc_DCRSDKSandPuff+tiles_to_bytes(96)
		dc.w tiles_to_bytes($7DF)

; ---------------------------------------------------------------------------
; Stays on its spot of ground while it plays its 8 pictures

Obj_DCRSDKSandPuff:
		move.w	(Camera_X_pos).w,d0
		move.w	(Events_fg_1).w,d1
		move.w	$30(a0),d2
		sub.w	d0,d2
		add.w	$32(a0),d2
		sub.w	d1,d2
		add.w	d2,x_pos(a0)
		move.w	d0,$30(a0)
		move.w	d1,$32(a0)
		subq.b	#1,$24(a0)
		bne.s	.draw
		addq.b	#1,$25(a0)
		moveq	#0,d0
		move.b	$25(a0),d0
		cmpi.b	#8,d0
		bhs.s	.delete
		moveq	#3,d1
		cmpi.b	#3,d0
		blo.s	.short
		moveq	#4,d1

.short:
		move.b	d1,$24(a0)
		add.w	d0,d0
		move.w	.tiles(pc,d0.w),art_tile(a0)

.draw:
		jmp	(Draw_Sprite).l
; ---------------------------------------------------------------------------

.delete:
		jmp	(Delete_Current_Sprite).l
; ---------------------------------------------------------------------------
.tiles:
		dc.w make_art_tile($5B8,1,0), make_art_tile($5C8,1,0), make_art_tile($694,1,0), make_art_tile($6A4,1,0)
		dc.w make_art_tile($79C,1,0), make_art_tile($7AC,1,0), make_art_tile($7DF,1,0), make_art_tile($7EF,1,0)

Map_DCRSDKSandPuff:
		dc.w 2
		dc.w 1
		dc.b -$20, $F
		dc.w 0, -$10

; ---------------------------------------------------------------------------
; Knuckles in Sonic's opening. He waits in his fighting stance, which faces right, so
; he is turned round for it. The original turns him itself for his run, so that is
; undone before its code runs.

Obj_DCRSDKIntroKnuckles:
		move.w	d7,-(sp)			; Process_Sprites counts the objects in it
		bsr.s	.run
		move.w	(sp)+,d7
		rts
; ---------------------------------------------------------------------------

.run:
		move.b	routine(a0),d7
		bsr.w	DCRSDK_Surfing
		blo.s	.origins
		tst.w	(Player_mode).w			; Tails flies down, facing right all the way
		bne.s	.walked
		cmpi.w	#4,(Tails_CPU_routine).w
		bne.s	.walked
		bclr	#Status_Facing,(Player_2+status).w
		bclr	#0,(Player_2+render_flags).w
		bra.s	.walked
; ---------------------------------------------------------------------------

.origins:
		cmpi.b	#8,d7
		bhi.s	.moving
		bne.s	.notmoving
		tst.w	x_vel(a0)
		beq.s	.notmoving

.moving:
		bsr.w	DCRSDK_IntroTailsStart
		bra.s	.tails

.notmoving:
		btst	#INTRO_FLAG_WALKED_IN,(Intro_flags).w
		bne.s	.tails
		tst.w	(Player_mode).w
		bne.s	.tails
		cmpi.w	#2,(Tails_CPU_routine).w	; about to fly down: not until Knuckles moves
		bne.s	.tails
		move.w	#$A,(Tails_CPU_routine).w

.tails:
		bsr.w	DCRSDK_IntroTailsWalk

.walked:
		cmpi.b	#$C,d7
		bne.s	.notleaving
		tst.b	render_flags(a0)
		bmi.s	.original
		cmpi.b	#ORIGINS_CARD_LATER,(Intro_card_wait).w
		bhs.s	.original
		addq.b	#1,(Intro_card_wait).w
		rts
; ---------------------------------------------------------------------------

.notleaving:
		cmpi.b	#6,d7
		beq.s	.stance

.original:
		jmp	(CutsceneKnux_AIZ1).l
; ---------------------------------------------------------------------------

.stance:
		bclr	#INTRO_FLAG_FLIPPED,(Intro_flags).w
		beq.s	.wait
		bchg	#0,render_flags(a0)

.wait:
		jsr	(Obj_Wait).l
		cmpi.b	#6,routine(a0)
		bne.s	.running
		bchg	#0,render_flags(a0)
		bset	#INTRO_FLAG_FLIPPED,(Intro_flags).w
		move.l	#Map_Knuckles,mappings(a0)
		moveq	#0,d0
		move.b	(Intro_stance).w,d0
		divu.w	#5,d0
		addi.b	#INTRO_STANCE_FRAME,d0
		move.b	d0,mapping_frame(a0)
		addq.b	#1,(Intro_stance).w
		cmpi.b	#4*5,(Intro_stance).w
		blo.s	.load
		clr.b	(Intro_stance).w

.load:
		jsr	(Knuckles_Load_PLC_661E0).l
		jmp	(Draw_Sprite).l
; ---------------------------------------------------------------------------

.running:
		move.l	#Map_CutsceneKnux,mappings(a0)
		lea	(DPLCPtr_CutsceneKnux).l,a2
		jsr	(Perform_DPLC).l
		jmp	(Draw_Sprite).l

; =============== S U B R O U T I N E =======================================
; Tails walks in from the left as Knuckles comes back from his dash.

DCRSDK_IntroTailsStart:
		tst.w	(Player_mode).w
		bne.s	.done
		cmpi.w	#2,(Tails_CPU_routine).w
		beq.s	.free
		cmpi.w	#$A,(Tails_CPU_routine).w
		bne.s	.done

.free:
		bset	#INTRO_FLAG_WALKED_IN,(Intro_flags).w
		bne.s	.done
		bset	#INTRO_FLAG_WALKING,(Intro_flags).w
		lea	(Player_2).w,a1
		move.w	(Camera_X_pos).w,d0
		subi.w	#INTRO_TAILS_LEFT,d0
		move.w	d0,x_pos(a1)
		clr.w	x_pos+2(a1)
		move.w	(Player_1+y_pos).w,d0
		addq.w	#4,d0
		move.w	d0,y_pos(a1)
		move.w	#INTRO_TAILS_SPEED,x_vel(a1)
		move.w	#INTRO_TAILS_SPEED,ground_vel(a1)	; for his walk
		clr.w	y_vel(a1)
		clr.b	anim(a1)
		clr.b	angle(a1)
		clr.b	status(a1)
		move.b	#$81,object_control(a1)
		move.w	#$100,priority(a1)
		ori.w	#high_priority,art_tile(a1)
		clr.w	(Tails_CPU_flight_timer).w
		move.w	#$A,(Tails_CPU_routine).w

.done:
		rts
; End of function DCRSDK_IntroTailsStart

; d7 = Knuckles' routine
DCRSDK_IntroTailsWalk:
		btst	#INTRO_FLAG_WALKING,(Intro_flags).w
		beq.s	.done
		lea	(Player_2).w,a1
		addi.l	#INTRO_TAILS_SPEED<<8,x_pos(a1)
		cmpi.b	#$C,d7
		bhs.s	.stop
		move.w	(Player_1+x_pos).w,d0
		subi.w	#INTRO_TAILS_BEHIND,d0
		cmp.w	x_pos(a1),d0
		bhi.s	.done

.stop:
		bclr	#INTRO_FLAG_WALKING,(Intro_flags).w
		clr.w	x_vel(a1)
		clr.w	ground_vel(a1)
		clr.b	object_control(a1)
		move.w	#6,(Tails_CPU_routine).w	; follow Sonic

.done:
		rts
; End of function DCRSDK_IntroTailsWalk

; =============== S U B R O U T I N E =======================================
; Every frame of a level, before it looks for Pause: keeps debug mode off during an
; opening, and skips it with Start, A, B or C once the screen has faded in. The skip
; saves the checkpoint that the game does as the opening ends, and starts there.

DCRSDK_Opening:
		btst	#INTRO_FLAG_ON,(Intro_flags).w
		beq.w	.done
		tst.w	(Current_zone_and_act).w
		bne.w	.over
		tst.b	(Level_started_flag).w
		bmi.w	.over
		tst.b	(Debug_mode_flag).w
		beq.s	.nodebug
		clr.b	(Debug_mode_flag).w
		bset	#INTRO_FLAG_DEBUG,(Intro_flags).w

.nodebug:
		tst.w	(Demo_mode_flag).w		; not with a demo's buttons
		bne.s	.done
		tst.b	(DCRSDK_options+OPT_SKIP_INTROS).w
		beq.s	.done
		move.b	(Ctrl_1_pressed).w,d0
		andi.b	#button_A_mask|button_B_mask|button_C_mask|button_start_mask,d0
		beq.s	.done
		move.w	(Palette_fade_timer).w,d0
		andi.w	#$7FFF,d0
		bne.s	.done
		clr.b	(Ctrl_1_pressed).w		; no pause, no jump
		move.b	#1,(Last_star_post_hit).w
		move.w	#$13A0,(Saved_X_pos).w
		move.w	#$41A,(Saved_Y_pos).w
		jsr	(Save_Level_Data).l
		move.w	#$1300,(Saved_camera_X_pos).w
		move.w	#$390,(Saved_camera_Y_pos).w
		move.w	#$390,(Saved_camera_max_Y_pos).w
		move.b	#2,(Saved_dynamic_resize_routine).w
		clr.w	(Saved_ring_count).w
		clr.l	(Saved_timer).w
		move.w	#1,(Restart_level_flag).w
		cmpi.b	#mus_AIZ1,(DCRSDK_last_music).w	; until Knuckles comes, the level's music is playing
		bne.s	.over
		move.b	#1,(DCRSDK_keep_music).w

.over:
		bclr	#INTRO_FLAG_ON,(Intro_flags).w
		btst	#INTRO_FLAG_DEBUG,(Intro_flags).w
		beq.s	.done
		move.b	#1,(Debug_mode_flag).w

.done:
		rts
; End of function DCRSDK_Opening

ArtUnc_DCRSDKSandPuff:
		binclude "DCRSDK/Sand Puff.unc"
		even
