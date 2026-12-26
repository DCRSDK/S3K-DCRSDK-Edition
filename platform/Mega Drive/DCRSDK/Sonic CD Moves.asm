; ===========================================================================
; DCRSDK Edition: SPIN DASH, PEEL OUT, DASH SOUNDS and CAMERA as in Sonic CD
;
; 68000 versions of src/dcrsdk_cd_moves.c and src/dcrsdk_cd_sounds.c. Both moves
; charge by themselves from one press: a timer counts the frames, and the speed
; climbs to twice the top speed (less half the top speed with speed shoes). Let go
; before the timer is full and nothing happens.
; ===========================================================================

CDSPIN_FULL =		45			; frames
CDSPIN_FIRST =		$16			; speed as the charge starts
CDSPIN_RATE =		75			; speed gained a frame
CDPEEL_FULL =		30
CDPEEL_RATE =		100
CDCAMERA_SPEED =	$600			; the view moves ahead from here
CDCAMERA_RATE =		2			; pixels a frame
CDCAMERA_MOST =		64
CDCHARGE_BIT =		7			; of spin_dash_counter: this charge is Sonic CD's

SPINDASH_OWN =		0
SPINDASH_NONE =		1
SPINDASH_STARTED =	2
SPINDASH_CHARGING =	3

; =============== S U B R O U T I N E =======================================
; Z clear while a0 charges Sonic CD's Spin Dash. He is a ball then, so the rolling
; routines ask. A tunnel that rolls him sets spin_dash_flag too, but not the bit.

DCRSDK_CDSpinCharging:
		tst.b	spin_dash_flag(a0)
		beq.s	.return
		btst	#Status_Roll,status(a0)
		beq.s	.return
		btst	#CDCHARGE_BIT,spin_dash_counter(a0)

.return:
		rts
; End of function DCRSDK_CDSpinCharging

; =============== S U B R O U T I N E =======================================
; At the start of each character's Spin Dash routine. a0 = the player, d1 = the pad's
; logical word. d0 = what was done, a SPINDASH_ number, and Z set if the game's own
; Spin Dash should go on. Trashes d1-d2.

DCRSDK_SpinDash:
		tst.b	spin_dash_flag(a0)
		beq.s	.idle
		bsr.s	DCRSDK_CDSpinCharging		; what he started, he finishes
		bne.s	DCRSDK_CDSpinDash

.own:
		moveq	#SPINDASH_OWN,d0
		rts
; ---------------------------------------------------------------------------

.idle:
		btst	#CDCHARGE_BIT,spin_dash_counter(a0)
		beq.s	.notcut
		clr.w	spin_dash_counter(a0)		; a charge cut short, by a hit or a spring

.notcut:
		tst.w	(Demo_mode_flag).w		; the demos were recorded with the game's own
		bne.s	.own

; Tails, catching up by himself, lets go sooner than Sonic CD's takes to charge
		cmpa.w	#Player_2,a0
		bne.s	.option
		cmpi.w	#8,(Tails_CPU_routine).w
		bne.s	.option
		tst.w	(Tails_CPU_idle_timer).w
		beq.s	.own

.option:
		move.b	(DCRSDK_options+OPT_SPIN_DASH).w,d0
		beq.s	.own
		subq.b	#1,d0
		bne.s	.none				; OFF
		cmpi.b	#8,anim(a0)
		bne.s	.none
		andi.b	#button_A_mask|button_B_mask|button_C_mask,d1
		beq.s	.none

		move.b	#1,spin_dash_flag(a0)
		move.b	#2,anim(a0)
		move.b	#$E,y_radius(a0)
		move.b	#7,x_radius(a0)
		bset	#Status_Roll,status(a0)
		moveq	#1,d0
		bsr.w	DCRSDK_CDLower
		move.w	#(1<<(CDCHARGE_BIT+8))|CDSPIN_FIRST,spin_dash_counter(a0)
		clr.w	ground_vel(a0)
		bsr.w	DCRSDK_PlayCharge
		moveq	#SPINDASH_STARTED,d0
		rts
; ---------------------------------------------------------------------------

.none:
		moveq	#SPINDASH_NONE,d0
		rts
; End of function DCRSDK_SpinDash

; =============== S U B R O U T I N E =======================================
; A frame of the charge.

DCRSDK_CDSpinDash:
		cmpi.b	#CDSPIN_FULL,spin_dash_flag(a0)
		bhs.s	.timed
		addq.b	#1,spin_dash_flag(a0)

.timed:
		bsr.w	DCRSDK_CDMostSpeed		; d0
		move.w	spin_dash_counter(a0),d2
		andi.w	#$7FFF,d2
		addi.w	#CDSPIN_RATE,d2
		cmp.w	d0,d2
		bls.s	.speed
		move.w	d0,d2

.speed:
		move.w	d2,spin_dash_counter(a0)
		bset	#CDCHARGE_BIT,spin_dash_counter(a0)
		btst	#button_down+8,d1
		bne.s	.done

		cmpi.b	#CDSPIN_FULL,spin_dash_flag(a0)
		seq	d1
		clr.b	spin_dash_flag(a0)
		clr.w	spin_dash_counter(a0)
		tst.b	d1
		bne.s	.launch
		move.b	#5,anim(a0)			; let go too soon: he stands up
		move.b	default_y_radius(a0),y_radius(a0)
		move.b	default_x_radius(a0),x_radius(a0)
		bclr	#Status_Roll,status(a0)
		moveq	#-1,d0
		bsr.s	DCRSDK_CDLower
		bra.s	.done
; ---------------------------------------------------------------------------

.launch:
		move.b	#2,anim(a0)			; off, still rolling
		btst	#Status_Facing,status(a0)
		beq.s	.right
		neg.w	d2

.right:
		move.w	d2,ground_vel(a0)
		bsr.w	DCRSDK_PlayLaunch

.done:
		moveq	#SPINDASH_CHARGING,d0
		rts
; End of function DCRSDK_CDSpinDash

; =============== S U B R O U T I N E =======================================
; Moves him down into the ball (d0 = 1), so it turns on the ground, or back up (-1).

DCRSDK_CDLower:
		move.w	d1,-(sp)
		move.b	default_y_radius(a0),d1
		subi.b	#$E,d1
		ext.w	d1
		tst.b	(Reverse_gravity_flag).w
		beq.s	.upright
		neg.w	d1

.upright:
		tst.w	d0
		bpl.s	.move
		neg.w	d1

.move:
		add.w	d1,y_pos(a0)
		move.w	(sp)+,d1
		rts
; End of function DCRSDK_CDLower

; =============== S U B R O U T I N E =======================================
; d0 = the fastest a charge gets. a4 = the player's speeds.

DCRSDK_CDMostSpeed:
		move.w	(a4),d0
		btst	#Status_SpeedShoes,status_secondary(a0)
		beq.s	.noshoes
		mulu.w	#3,d0
		lsr.w	#1,d0
		rts

.noshoes:
		add.w	d0,d0
		rts
; End of function DCRSDK_CDMostSpeed

; =============== S U B R O U T I N E =======================================
; d2 = a0's speed along the ground for his rolling animation, which quickens with
; the charge. N as from a move.

DCRSDK_RollSpeed:
		bsr.w	DCRSDK_CDSpinCharging
		bne.s	.charging
		move.w	ground_vel(a0),d2
		rts

.charging:
		move.w	spin_dash_counter(a0),d2
		andi.w	#$7FFF,d2
		rts
; End of function DCRSDK_RollSpeed

; =============== S U B R O U T I N E =======================================
; d1 = the speed across that Tails' tails trail behind. a2 = Tails.

DCRSDK_TrailSpeed:
		exg	a0,a2
		move.w	x_vel(a0),d1
		bsr.w	DCRSDK_CDSpinCharging
		beq.s	.return
		move.w	spin_dash_counter(a0),d1
		andi.w	#$7FFF,d1
		btst	#Status_Facing,status(a0)
		beq.s	.return
		neg.w	d1

.return:
		exg	a0,a2
		rts
; End of function DCRSDK_TrailSpeed

; =============== S U B R O U T I N E =======================================
; In MoveCameraX: adds to d0 how far ahead of him the view is. Trashes d1.

DCRSDK_CDCamera:
		tst.b	(DCRSDK_options+OPT_CAMERA).w
		beq.w	.off
		tst.w	(Demo_mode_flag).w
		bne.w	.off
		movem.l	d2/a0,-(sp)
		lea	(Player_1).w,a0
		tst.w	(Level_frame_counter).w
		bne.s	.started
		clr.b	(DCRSDK_camera_ahead).w

.started:
		moveq	#0,d2				; d2 = where the view should go
		cmpi.b	#2,routine(a0)
		bne.s	.move				; hurt
		tst.b	object_control(a0)
		bne.s	.move
		tst.b	(Ctrl_1_locked).w
		bne.s	.move

		move.w	(DCRSDK_peelout_charge).w,d1
		tst.b	(DCRSDK_peelout_active).w
		bne.s	.charge
		bsr.w	DCRSDK_CDSpinCharging
		beq.s	.notcd
		move.w	spin_dash_counter(a0),d1
		andi.w	#$7FFF,d1
		bra.s	.charge
; ---------------------------------------------------------------------------

.notcd:
		tst.b	spin_dash_flag(a0)
		beq.s	.speed
		cmpi.b	#9,anim(a0)
		bne.s	.speed
		move.w	#CDCAMERA_SPEED,d1		; the game's own is as fast from the first press

.charge:
		btst	#Status_Facing,status(a0)
		beq.s	.compare
		neg.w	d1
		bra.s	.compare
; ---------------------------------------------------------------------------

.speed:
		move.w	ground_vel(a0),d1

.compare:
		cmpi.w	#CDCAMERA_SPEED,d1
		blt.s	.notright
		moveq	#CDCAMERA_MOST,d2

.notright:
		cmpi.w	#-CDCAMERA_SPEED,d1
		bgt.s	.move
		moveq	#-CDCAMERA_MOST,d2

.move:
		move.b	(DCRSDK_camera_ahead).w,d1
		cmp.b	d2,d1
		beq.s	.there
		blt.s	.up
		subq.b	#CDCAMERA_RATE*2,d1

.up:
		addq.b	#CDCAMERA_RATE,d1
		move.b	d1,(DCRSDK_camera_ahead).w

.there:
		ext.w	d1
		add.w	d1,d0
		movem.l	(sp)+,d2/a0
		rts
; ---------------------------------------------------------------------------

.off:
		clr.b	(DCRSDK_camera_ahead).w
		rts
; End of function DCRSDK_CDCamera

; =============== S U B R O U T I N E =======================================
; The sounds of the Spin Dash and the Peel Out, as DASH SOUNDS has them.

DCRSDK_PlayCharge:
		tst.b	(DCRSDK_options+OPT_DASH_SOUNDS).w
		bne.s	.cd
		moveq	#signextendB(sfx_Spindash),d0
		jmp	(Play_SFX).l

.cd:
		st	(DCRSDK_dash_sound).w
		moveq	#signextendB(sfx_CDCharge),d0
		bra.s	DCRSDK_PlayCDSound
; ---------------------------------------------------------------------------

DCRSDK_PlayLaunch:
		tst.b	(DCRSDK_options+OPT_DASH_SOUNDS).w
		bne.s	.cd
		moveq	#signextendB(sfx_Dash),d0
		jmp	(Play_SFX).l

.cd:
		clr.b	(DCRSDK_dash_sound).w
		moveq	#signextendB(sfx_CDLaunch),d0

; The driver takes these numbers for sounds that go on while they are asked for. With no
; such sound on record, it starts them like any other.
DCRSDK_PlayCDSound:
		stopZ80
		clr.b	(Z80_RAM+zContinuousSFX).l
		startZ80
		jmp	(Play_SFX).l
; End of function DCRSDK_PlayCharge

; =============== S U B R O U T I N E =======================================
; Every frame of a level, after the objects: once nobody is charging, let go too soon
; or hit, the charge's sound stops.

DCRSDK_DashSoundFrame:
		tst.b	(DCRSDK_dash_sound).w
		beq.s	.done
		tst.b	(Player_1+spin_dash_flag).w
		bne.s	.done
		tst.b	(Player_2+spin_dash_flag).w
		bne.s	.done
		tst.b	(DCRSDK_peelout_active).w
		bne.s	.done
		clr.b	(DCRSDK_dash_sound).w
		moveq	#signextendB(sfx_CDStop),d0
		bra.s	DCRSDK_PlayCDSound

.done:
		rts
; End of function DCRSDK_DashSoundFrame

; =============== S U B R O U T I N E =======================================
; In SndDrvInit, before the Z80 starts. The driver's list of sounds, in Z80 RAM, has
; three that the game never uses. They become Sonic CD's.

DCRSDK_AddCDSounds:
		lea	.sounds(pc),a0
		lea	(Z80_RAM+z80_SFXPointers+((sfx_CDCharge-sfx__First)*2)).l,a1
		moveq	#3-1,d0

.sound:
		move.w	(a0)+,d1
		move.b	d1,(a1)+			; low byte first
		lsr.w	#8,d1
		move.b	d1,(a1)+
		dbf	d0,.sound
		rts
; ---------------------------------------------------------------------------
.sounds:
		dc.w ((Sound_CDCharge-SndBank)&$7FFF)|$8000
		dc.w ((Sound_CDLaunch-SndBank)&$7FFF)|$8000
		dc.w ((Sound_CDStop-SndBank)&$7FFF)|$8000
; End of function DCRSDK_AddCDSounds
