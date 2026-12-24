; ===========================================================================
; DCRSDK Edition: METAL SONIC, after Amy on Data Select and the level select
;
; 68000 version of src/dcrsdk_metal.c. He is character 5 in a save slot and starts the game
; as Sonic. His pictures, colours and other screens go through Amy's routines in
; 'DCRSDK/Amy.asm', which says how the two are told apart. Here are his sprites in a level,
; and the homing attack that he has in place of the insta-shield. The rest of Sonic's moves
; are his too: the drop dash, peel-out, shields, and Super and Hyper.
; ===========================================================================

METAL_SHOWN =		$800			; in DCRSDK_origins_shown, apart from Amy's
METAL_FLIGHT_FRAME =	251			; in Metal_Art: four steps for each of the four slopes
METAL_FLIGHT_MAP_SIZE =	$200			; each step's mappings answer every frame number

METAL_JUMP_DASH =	3			; DCRSDK_amy_move, after her two
METAL_HOMING =		4

METAL_REACH =		150			; how far off a target can be, each way
METAL_SPEED =		$800			; of the homing attack and the jump dash. METAL_SPEED/$100 is
						; a power of 2, as DCRSDK_MetalAim shifts by it
METAL_BOUNCE =		$500
METAL_CHASE =		32			; frames

; =============== S U B R O U T I N E =======================================
; In DCRSDK_AmyPLC, with him playing. a2 = the object, d0 = its frame, d1 = 0 if a script has
; chosen that. Sets its mappings, and returns the list a1, the place d0 in it and the number
; d1 to add to that, for DCRSDK_origins_shown. Trashes d2-d4.

DCRSDK_MetalFrame:
		move.w	d0,d3
		subi.w	#$21,d3
		cmpi.w	#$10,d3
		bhs.s	.notrunning
		andi.w	#$C,d3				; the slope
		tst.b	(Super_Sonic_Knux_flag).w
		beq.s	.normal

; Super Sonic's run is a flight, in the levels, The Doomsday and the ending
		move.b	(DCRSDK_amy_clock).w,d0
		lsr.w	#2,d0
		andi.w	#3,d0
		move.w	d0,d2
		mulu.w	#METAL_FLIGHT_MAP_SIZE,d2
		addi.l	#Metal_DDZ_MAP,d2
		add.w	d3,d0
		bra.s	.flight
; ---------------------------------------------------------------------------

.notrunning:
		moveq	#0,d3

.normal:
		tst.b	d1
		beq.s	.level
		bsr.s	DCRSDK_MetalPeeling
		beq.s	.level
		moveq	#3,d0
		and.w	d4,d0
		add.w	d3,d0
		move.b	d0,mapping_frame(a2)
		addq.b	#1,mapping_frame(a2)		; frame 0 is blank, as Sonic's is
		move.l	#Metal_PEEL_MAP,d2

.flight:
		addi.w	#METAL_FLIGHT_FRAME,d0
		bra.s	.mapped
; ---------------------------------------------------------------------------

.level:
		move.l	#Metal_Data,d2			; Metal_MAP

.mapped:
		move.l	d2,mappings(a2)
		lea	(Metal_Art).l,a1
		move.w	#METAL_SHOWN,d1
		rts
; End of function DCRSDK_MetalFrame

; Z clear if a2 is running at the peel-out's full speed, or charging it: as in
; DCRSDK_OriginsPLC. d4 = the step. Trashes d2.
DCRSDK_MetalPeeling:
		tst.b	(DCRSDK_options+OPT_PEEL_OUT).w
		beq.s	.done
		tst.b	(Super_Sonic_Knux_flag).w
		bne.s	.no
		cmpa.w	#Player_1,a2
		bne.s	.no
		tst.b	object_control(a2)
		bne.s	.no
		tst.b	anim(a2)
		bne.s	.no
		moveq	#(1<<Status_InAir)|(1<<Status_Roll)|(1<<Status_Push),d2
		and.b	status(a2),d2
		bne.s	.no
		tst.b	(DCRSDK_peelout_active).w
		beq.s	.running
		move.b	(DCRSDK_peelout_clock).w,d4
		cmpi.w	#ORIGINS_PEEL_SPEED,(DCRSDK_peelout_charge).w
		bls.s	.no

.yes:
		moveq	#1,d2
		rts
; ---------------------------------------------------------------------------

.running:
		move.b	anim_frame(a2),d4
		move.w	ground_vel(a2),d2
		bpl.s	.positive
		neg.w	d2

.positive:
		cmpi.w	#ORIGINS_PEEL_SPEED,d2
		bhs.s	.yes

.no:
		moveq	#0,d2

.done:
		rts
; End of function DCRSDK_MetalPeeling

; ===========================================================================
; THE HOMING ATTACK, after "SCHG How-to: Create a Homing Attack from scratch" (Selbi, Sonic
; Retro). Jump pressed again in a jump flies him at the nearest badnik, boss or unbroken
; monitor ahead of him and on the screen. With none there he does what Sonic would, or where
; that is an insta-shield or nothing, a dash straight ahead. Once a jump, but a hit throws him
; up and gives it back. It stays a rolling jump to the game, so it breaks what that breaks.
;
; He is aimed again each frame, for METAL_CHASE frames at most; the guide aims once, and
; gravity pulls him under anything far. Something that changes his speed ends the chase.
; double_jump_flag is 2 for it: 1 would be the insta-shield, which nothing can hurt.
; ===========================================================================

; Z clear if a0 is Metal Sonic in a rolling jump
DCRSDK_MetalJumping:
		cmpa.w	#Player_1,a0
		bne.s	.no
		tst.b	jumping(a0)
		beq.s	.done
		tst.b	object_control(a0)
		bne.s	.no
		cmpi.b	#2,anim(a0)
		bne.s	.no
		bra.w	DCRSDK_IsMetal
; ---------------------------------------------------------------------------

.no:
		ori	#4,ccr

.done:
		rts
; End of function DCRSDK_MetalJumping

; Z clear if a1 is something to home in on. Trashes d3.
DCRSDK_MetalTarget:
		tst.b	render_flags(a1)
		bpl.s	.no				; off the screen
		move.b	collision_flags(a1),d3
		beq.s	.done				; nothing to hit
		andi.b	#$C0,d3
		beq.s	.yes				; a badnik, or a boss that can be hit
		cmpi.b	#$46,collision_flags(a1)
		bne.s	.no
		cmpi.l	#Obj_Monitor,(a1)
		bne.s	.yes
		cmpi.b	#2,routine(a1)
		bhi.s	.no
		tst.b	subtype(a1)			; Robotnik's
		beq.s	.done
		cmpi.b	#2,subtype(a1)			; and Robotnik's
		beq.s	.no

.yes:
		moveq	#1,d3
		rts
; ---------------------------------------------------------------------------

.no:
		moveq	#0,d3

.done:
		rts
; End of function DCRSDK_MetalTarget

; =============== S U B R O U T I N E =======================================
; Sends him at a1. Trashes d0-d2.

DCRSDK_MetalAim:
		move.w	x_pos(a1),d1
		sub.w	x_pos(a0),d1
		move.w	y_pos(a1),d2
		sub.w	y_pos(a0),d2
		tst.b	(Reverse_gravity_flag).w
		beq.s	.upright
		neg.w	d2

.upright:
		jsr	(GetArcTan).l
		jsr	(GetSineCosine).l
	if METAL_SPEED<>(1<<3)<<8
		fatal "DCRSDK_MetalAim's shifts are for a METAL_SPEED of $800"
	endif
		asl.w	#3,d1
		asl.w	#3,d0
		move.w	d1,x_vel(a0)
		move.w	d0,y_vel(a0)
		move.w	d1,(DCRSDK_metal_x_vel).w
		move.w	d0,(DCRSDK_metal_y_vel).w
		rts
; End of function DCRSDK_MetalAim

; =============== S U B R O U T I N E =======================================
; Each frame in the air, before anything looks at his jump. Z clear while he is chasing: as
; he is not jumping, letting go of the button must not cut it short.

DCRSDK_MetalChase:
		cmpi.b	#METAL_JUMP_DASH,(DCRSDK_amy_move).w
		blo.w	.no
		cmpa.w	#Player_1,a0
		bne.w	.no
		tst.b	double_jump_flag(a0)
		beq.s	.over
		bsr.w	DCRSDK_MetalJumping
		beq.s	.over
		cmpi.b	#METAL_HOMING,(DCRSDK_amy_move).w
		bne.s	.no
		movea.w	(DCRSDK_metal_target).w,a1
		subq.b	#1,(DCRSDK_metal_clock).w
		beq.s	.missed

		; gravity and the air controls change his speed by less than $180 a frame
		move.w	x_vel(a0),d0
		sub.w	(DCRSDK_metal_x_vel).w,d0
		addi.w	#$180,d0
		cmpi.w	#$180*2,d0
		bhi.s	.missed
		move.w	y_vel(a0),d0
		sub.w	(DCRSDK_metal_y_vel).w,d0
		addi.w	#$180,d0
		cmpi.w	#$180*2,d0
		bhi.s	.missed
		bsr.w	DCRSDK_MetalTarget
		beq.s	.missed
		move.w	x_pos(a1),d0
		sub.w	x_pos(a0),d0
		addi.w	#METAL_REACH*2,d0
		cmpi.w	#METAL_REACH*4,d0
		bhi.s	.missed				; something else is there now
		move.w	y_pos(a1),d0
		sub.w	y_pos(a0),d0
		addi.w	#METAL_REACH*2,d0
		cmpi.w	#METAL_REACH*4,d0
		bhi.s	.missed
		bsr.w	DCRSDK_MetalAim
		moveq	#1,d0
		rts
; ---------------------------------------------------------------------------

.over:
		clr.b	(DCRSDK_amy_move).w
		bra.s	.no
; ---------------------------------------------------------------------------

.missed:
		move.b	#METAL_JUMP_DASH,(DCRSDK_amy_move).w

.no:
		moveq	#0,d0
		rts
; End of function DCRSDK_MetalChase

; =============== S U B R O U T I N E =======================================
; Jump pressed in the air. Z clear if there was a target and he is on his way to it.

DCRSDK_MetalHome:
		bsr.w	DCRSDK_MetalJumping
		beq.w	DCRSDK_MetalDashSound.done
		movem.l	d4-d5/a2-a3,-(sp)
		lea	(Collision_response_list).w,a2
		move.w	(a2)+,d4			; bytes
		moveq	#-1,d5				; the nearest's distance, squared
		bra.w	.next
; ---------------------------------------------------------------------------

.object:
		movea.w	(a2)+,a1
		move.w	x_pos(a1),d1
		sub.w	x_pos(a0),d1
		btst	#Status_Facing,status(a0)
		beq.s	.right
		neg.w	d1

.right:
		tst.w	d1
		bmi.s	.next				; behind him
		cmpi.w	#METAL_REACH,d1
		bhi.s	.next
		move.w	y_pos(a1),d2
		sub.w	y_pos(a0),d2
		bpl.s	.below
		neg.w	d2

.below:
		cmpi.w	#METAL_REACH,d2
		bhi.s	.next
		bsr.w	DCRSDK_MetalTarget
		beq.s	.next
		mulu.w	d1,d1
		mulu.w	d2,d2
		add.l	d2,d1
		cmp.l	d5,d1
		bhs.s	.next
		move.l	d1,d5
		movea.l	a1,a3

.next:
		subq.w	#2,d4
		bpl.s	.object
		movea.l	a3,a1
		not.l	d5				; 0 if there was none
		movem.l	(sp)+,d4-d5/a2-a3		; keeps the flags
		beq.s	DCRSDK_MetalDashSound.done
		move.w	a1,(DCRSDK_metal_target).w
		jsr	(DCRSDK_DropDashStart).l	; held on until he lands, it is still that
		move.b	#METAL_CHASE,(DCRSDK_metal_clock).w
		move.b	#METAL_HOMING,(DCRSDK_amy_move).w
		movea.w	(DCRSDK_metal_target).w,a1
		bsr.w	DCRSDK_MetalAim

DCRSDK_MetalDashSound:
		move.b	#2,double_jump_flag(a0)
		moveq	#signextendB(sfx_Dash),d0
		jsr	(Play_SFX).l
		moveq	#1,d0

.done:
		rts
; End of function DCRSDK_MetalHome

; =============== S U B R O U T I N E =======================================
; and with no target, where Sonic would have his insta-shield or nothing. Z clear if it was
; Metal Sonic, who has dashed.

DCRSDK_MetalDash:
		bsr.w	DCRSDK_MetalJumping
		beq.s	DCRSDK_MetalDashSound.done
		move.b	#METAL_JUMP_DASH,(DCRSDK_amy_move).w
		move.w	#METAL_SPEED,d0
		move.w	x_vel(a0),d1
		btst	#Status_Facing,status(a0)
		beq.s	.right
		neg.w	d1

.right:
		cmp.w	d0,d1				; it never slows him down
		bge.s	.fast
		btst	#Status_Facing,status(a0)
		beq.s	.store
		neg.w	d0

.store:
		move.w	d0,x_vel(a0)

.fast:
		clr.w	y_vel(a0)
		bra.s	DCRSDK_MetalDashSound
; End of function DCRSDK_MetalDash

; =============== S U B R O U T I N E =======================================
; The player a0 has destroyed a badnik or monitor, or hit a boss. Keeps every register.

DCRSDK_MetalBounce:
		cmpi.b	#METAL_JUMP_DASH,(DCRSDK_amy_move).w
		blo.s	.done
		tst.b	double_jump_flag(a0)
		beq.s	.done
		bsr.w	DCRSDK_MetalJumping
		beq.s	.done
		clr.w	x_vel(a0)
		move.w	#-METAL_BOUNCE,y_vel(a0)
		clr.b	double_jump_flag(a0)
		clr.b	(DCRSDK_amy_move).w
		clr.b	(DCRSDK_dropdash_charge).w

.done:
		rts
; End of function DCRSDK_MetalBounce
