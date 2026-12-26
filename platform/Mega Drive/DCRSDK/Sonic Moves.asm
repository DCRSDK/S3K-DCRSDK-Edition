; ===========================================================================
; DCRSDK Edition: Sonic's drop dash and peel-out (Sonic CD's own is in Sonic CD Moves.asm)
;
; 68000 versions of src/dropdash.c and src/peelout.c. The insta-shield option is
; a test in Sonic_InstaShield itself.
; ===========================================================================

DROPDASH_READY =	22		; charge at which landing launches
DROPDASH_CANCELLED =	$FF		; let go too soon: no more until the next jump
PEELOUT_RATE =		$60		; speed gained a frame
PEELOUT_LEAST =		$600		; letting go below this does nothing
PEELOUT_MOST =		$C00
PEELOUT_MOST_WATER =	$600

; =============== S U B R O U T I N E =======================================
; Whether Sonic could drop dash as he is now: Z clear if so. Trashes d0.

DCRSDK_DropDashAllowed:
		tst.b	(DCRSDK_options+OPT_DROP_DASH).w
		beq.s	.no
		tst.w	(Demo_mode_flag).w		; the demos were recorded without it
		bne.s	.no
		cmpa.w	#Player_1,a0
		bne.s	.no
		tst.b	character_id(a0)
		bne.s	.no
		tst.b	object_control(a0)
		bne.s	.no
		move.b	status_secondary(a0),d0
		andi.b	#(1<<Status_Shield)|(1<<Status_FireShield)|(1<<Status_LtngShield)|(1<<Status_BublShield),d0
		bne.s	.no
		tst.b	(Super_Sonic_Knux_flag).w
		bne.s	.no
		tst.w	(Competition_mode).w
		bne.s	.no
		tst.w	(Debug_placement_mode).w
		bne.s	.no
		moveq	#1,d0
		rts

.no:
		moveq	#0,d0
		rts
; End of function DCRSDK_DropDashAllowed

; =============== S U B R O U T I N E =======================================
; Sonic has pressed jump again in the air. The insta-shield still follows.

DCRSDK_DropDashStart:
		tst.b	(DCRSDK_dropdash_charge).w
		bne.s	.done
		btst	#Status_Roll,status(a0)
		beq.s	.done
		bsr.s	DCRSDK_DropDashAllowed
		beq.s	.done

		; turning Super comes first
		jsr	(DCRSDK_SonicCanTransform).l
		bne.s	.done
		move.b	#2,(DCRSDK_dropdash_charge).w

.done:
		rts
; End of function DCRSDK_DropDashStart

; =============== S U B R O U T I N E =======================================
; Every frame Sonic is in the air, before his own air moves.

DCRSDK_SonicInAir:
		jsr	(DCRSDK_AmyInAir).l
		clr.b	(DCRSDK_peelout_active).w
		tst.b	(DCRSDK_dropdash_charge).w
		beq.s	.done
		tst.b	jumping(a0)
		beq.s	.clear
		btst	#Status_Roll,status(a0)
		beq.s	.clear
		bsr.w	DCRSDK_DropDashAllowed
		beq.s	.clear
		move.b	(Ctrl_1_held_logical).w,d0
		andi.b	#button_A_mask|button_B_mask|button_C_mask,d0
		bne.s	.held
		st	(DCRSDK_dropdash_charge).w	; DROPDASH_CANCELLED

.done:
		rts
; ---------------------------------------------------------------------------

.held:
		cmpi.b	#DROPDASH_READY,(DCRSDK_dropdash_charge).w
		bhs.s	.done				; ready, or cancelled
		addq.b	#1,(DCRSDK_dropdash_charge).w
		cmpi.b	#DROPDASH_READY,(DCRSDK_dropdash_charge).w
		bne.s	.done
		moveq	#signextendB(sfx_Spindash),d0
		jmp	(Play_SFX).l
; ---------------------------------------------------------------------------

.clear:
		clr.b	(DCRSDK_dropdash_charge).w
		rts
; End of function DCRSDK_SonicInAir

; =============== S U B R O U T I N E =======================================
; After Sonic's movement, while there is a charge: launches him once he has landed.

DCRSDK_DropDashLand:
		btst	#Status_InAir,status(a0)
		bne.w	.done
		move.b	(DCRSDK_dropdash_charge).w,d1
		clr.b	(DCRSDK_dropdash_charge).w
		cmpi.b	#DROPDASH_READY,d1
		bne.w	.done
		bsr.w	DCRSDK_DropDashAllowed
		beq.w	.done
		cmpi.b	#4,routine(a0)
		bhs.w	.done
		move.b	(Ctrl_1_held_logical).w,d1
		move.b	d1,d0
		andi.b	#button_A_mask|button_B_mask|button_C_mask,d0
		beq.w	.done
		btst	#button_right,d1
		beq.s	.notright
		bclr	#Status_Facing,status(a0)

.notright:
		btst	#button_left,d1
		beq.s	.notleft
		bset	#Status_Facing,status(a0)

.notleft:
		; d2 = speed along the ground and d3 = across, both in the direction he faces
		move.w	ground_vel(a0),d2
		move.w	x_vel(a0),d3
		btst	#Status_Facing,status(a0)
		beq.s	.right
		neg.w	d2
		neg.w	d3

.right:
		tst.w	d3
		bmi.s	.backwards
		asr.w	#2,d2				; landing forwards: a quarter of his speed is added
		addi.w	#$800,d2
		cmpi.w	#$C00,d2
		ble.s	.launch
		move.w	#$C00,d2
		bra.s	.launch

.backwards:
		asr.w	#1,d2				; landing backwards: half is taken off on a slope
		tst.b	angle(a0)
		bne.s	.slope
		moveq	#0,d2				; and none on the flat

.slope:
		addi.w	#$800,d2

.launch:
		btst	#Status_Facing,status(a0)
		beq.s	.store
		neg.w	d2

.store:
		move.w	d2,ground_vel(a0)

		; into a ball, as when rolling
		move.b	y_radius(a0),d0
		subi.b	#$E,d0
		ext.w	d0
		tst.b	(Reverse_gravity_flag).w
		beq.s	.upright
		neg.w	d0

.upright:
		move.b	angle(a0),d1
		addi.b	#$40,d1
		bpl.s	.floor
		neg.w	d0

.floor:
		add.w	d0,y_pos(a0)
		move.b	#$E,y_radius(a0)
		move.b	#7,x_radius(a0)
		move.b	#2,anim(a0)
		bset	#Status_Roll,status(a0)
		bclr	#Status_Push,status(a0)

		moveq	#0,d0
		move.b	angle(a0),d0
		jsr	(GetSineCosine).l
		muls.w	d2,d1
		asr.l	#8,d1
		move.w	d1,x_vel(a0)
		muls.w	d2,d0
		asr.l	#8,d0
		move.w	d0,y_vel(a0)

		btst	#Status_Underwater,status(a0)
		bne.s	.sound
		cmpi.b	#12,air_left(a0)
		blo.s	.sound
		lea	(Dust).w,a1
		move.l	#Obj_DCRSDKDropDashDust,(a1)
		move.l	#Map_DashDust,mappings(a1)
		move.w	#$80,priority(a1)
		move.b	#$10,width_pixels(a1)
		move.b	#$18,height_pixels(a1)
		move.w	#make_art_tile(ArtTile_DashDust,0,0),d0
		move.w	art_tile(a0),d1
		andi.w	#high_priority,d1
		or.w	d1,d0
		move.w	d0,art_tile(a1)
		move.w	#tiles_to_bytes(ArtTile_DashDust),vram_art(a1)
		move.w	#Player_1,parent(a1)
		move.w	x_pos(a0),x_pos(a1)
		move.w	y_pos(a0),y_pos(a1)
		move.b	status(a0),d0
		andi.b	#1,d0
		tst.b	(Reverse_gravity_flag).w
		beq.s	.dustupright
		ori.b	#2,d0

.dustupright:
		ori.b	#4,d0
		move.b	d0,render_flags(a1)
		clr.b	anim(a1)
		move.b	#(7*2),anim_frame_timer(a1)	; seven pictures, two frames each
		st	$34(a1)				; no picture is loaded

.sound:
		moveq	#signextendB(sfx_Dash),d0
		jmp	(Play_SFX).l

.done:
		rts
; End of function DCRSDK_DropDashLand

; ---------------------------------------------------------------------------
; One turn of the spin dash's dust, left where Sonic launched. It borrows the dust
; object, and gives it back when it ends or something else wants it.

Obj_DCRSDKDropDashDust:
		tst.b	anim(a0)			; a spin dash or splash has started
		bne.s	.finish
		moveq	#7*2,d0
		sub.b	anim_frame_timer(a0),d0
		lsr.b	#1,d0
		cmpi.b	#7,d0
		bhs.s	.finish
		addi.b	#$A,d0
		move.b	d0,mapping_frame(a0)
		subq.b	#1,anim_frame_timer(a0)
		jsr	(DashDust_Load_DPLC).l
		jmp	(Draw_Sprite).l
; ---------------------------------------------------------------------------

.finish:
		move.l	#Obj_DashDust,(a0)
		clr.b	prev_anim(a0)
		clr.b	anim_frame(a0)
		clr.b	anim_frame_timer(a0)
		tst.b	routine(a0)
		beq.s	.restart			; not set up yet: it does that itself
		move.b	#2,routine(a0)

.restart:
		jmp	(Obj_DashDust).l

; =============== S U B R O U T I N E =======================================
; Starts, charges and releases the peel-out. Called at the start of
; SonicKnux_Spindash; Z clear means Sonic is charging, and is held in place as he
; is during a spin dash.

DCRSDK_PeelOut:
		tst.b	(DCRSDK_amy).w
		bmi.w	.cancel				; not Amy's
		tst.b	(DCRSDK_options+OPT_PEEL_OUT).w
		beq.w	.cancel
		tst.w	(Demo_mode_flag).w		; the demos were recorded without it
		bne.w	.cancel
		cmpa.w	#Player_1,a0
		bne.w	.no
		tst.b	character_id(a0)
		bne.w	.cancel
		tst.w	(Competition_mode).w
		bne.w	.cancel
		tst.b	object_control(a0)
		bne.w	.cancel
		tst.b	spin_dash_flag(a0)
		bne.w	.cancel
		tst.b	(DCRSDK_peelout_active).w
		bne.s	.active

		move.w	ground_vel(a0),d0
		cmpi.b	#2,(DCRSDK_options+OPT_PEEL_OUT).w
		bne.s	.notcd
		tst.w	d0				; Sonic CD's: standing still, on any floor
		bne.w	.no
		move.b	angle(a0),d0
		addi.b	#$20,d0
		andi.b	#$C0,d0
		bne.w	.no
		bra.s	.buttons
; ---------------------------------------------------------------------------

.notcd:
		addi.w	#$80-1,d0
		cmpi.w	#($80*2)-1,d0
		bhs.w	.no
		tst.b	angle(a0)
		bne.w	.no

.buttons:
		move.b	(Ctrl_1_held_logical).w,d0
		andi.b	#button_up_mask|button_down_mask,d0
		cmpi.b	#button_up_mask,d0
		bne.w	.no
		move.b	(Ctrl_1_pressed_logical).w,d0
		andi.b	#button_A_mask|button_B_mask|button_C_mask,d0
		beq.w	.no
		move.b	#1,(DCRSDK_peelout_active).w
		clr.w	(DCRSDK_peelout_charge).w
		clr.w	(DCRSDK_peelout_clock).w
		move.b	#1,(DCRSDK_peelout_timer).w
		jsr	(DCRSDK_PlayCharge).l
		bra.s	.charging
; ---------------------------------------------------------------------------

.active:
		move.b	(Level_frame_counter+1).w,d0
		sub.b	(DCRSDK_peelout_time).w,d0
		subq.b	#1,d0
		bne.w	.cancel				; something else had hold of him since
		cmpi.b	#CDPEEL_FULL,(DCRSDK_peelout_timer).w
		bhs.s	.timed
		addq.b	#1,(DCRSDK_peelout_timer).w

.timed:
		btst	#button_up,(Ctrl_1_held_logical).w
		beq.s	.release
		cmpi.b	#2,(DCRSDK_options+OPT_PEEL_OUT).w
		bne.s	.notcdcharge
		jsr	(DCRSDK_CDMostSpeed).l
		move.w	(DCRSDK_peelout_charge).w,d1
		addi.w	#CDPEEL_RATE,d1
		cmp.w	d0,d1
		bls.s	.cdspeed
		move.w	d0,d1

.cdspeed:
		move.w	d1,(DCRSDK_peelout_charge).w
		bra.s	.charging
; ---------------------------------------------------------------------------

.notcdcharge:
		move.w	#PEELOUT_MOST,d1
		btst	#Status_Underwater,status(a0)
		beq.s	.dry
		move.w	#PEELOUT_MOST_WATER,d1

.dry:
		cmp.w	(DCRSDK_peelout_charge).w,d1
		bls.s	.charging
		addi.w	#PEELOUT_RATE,(DCRSDK_peelout_charge).w

.charging:
		move.b	(Level_frame_counter+1).w,(DCRSDK_peelout_time).w
		clr.w	ground_vel(a0)
		clr.w	x_vel(a0)
		clr.w	y_vel(a0)
		clr.b	anim(a0)			; the walk; DCRSDK_PeelOutAnimate speeds it up
		moveq	#1,d0
		rts
; ---------------------------------------------------------------------------

.release:
		clr.b	(DCRSDK_peelout_active).w
		move.w	#$FF,anim(a0)			; the walk from its start
		move.w	(DCRSDK_peelout_charge).w,d0
		cmpi.b	#2,(DCRSDK_options+OPT_PEEL_OUT).w
		bne.s	.notcdrelease
		cmpi.b	#CDPEEL_FULL,(DCRSDK_peelout_timer).w
		blo.s	.no
		bra.s	.fast
; ---------------------------------------------------------------------------

.notcdrelease:
		cmpi.w	#PEELOUT_LEAST,d0
		blo.s	.no

.fast:
		btst	#Status_Facing,status(a0)
		beq.s	.launch
		neg.w	d0

.launch:
		move.w	d0,ground_vel(a0)
		move.w	d0,x_vel(a0)
		jsr	(DCRSDK_PlayLaunch).l
		bra.s	.no
; ---------------------------------------------------------------------------

.cancel:
		clr.b	(DCRSDK_peelout_active).w

.no:
		moveq	#0,d0
		rts
; End of function DCRSDK_PeelOut

; =============== S U B R O U T I N E =======================================
; In place of Animate_Sonic's walk and run while he charges on the spot.

DCRSDK_PeelOutAnimate:
		moveq	#0,d0
		move.b	(DCRSDK_peelout_charge).w,d0	; high byte
		mulu.w	#40,d0
		divu.w	#3,d0
		addi.w	#20,d0
		add.w	d0,(DCRSDK_peelout_clock).w
		moveq	#0,d1
		move.b	(DCRSDK_peelout_clock).w,d1
		cmpi.w	#$600,(DCRSDK_peelout_charge).w
		bhs.s	.run
		andi.w	#7,d1
		lea	(AniSonic00).l,a1
		tst.b	(Super_Sonic_Knux_flag).w
		beq.s	.frame
		lea	(AniSuperSonic00).l,a1
		bra.s	.frame
; ---------------------------------------------------------------------------

.run:
		andi.w	#3,d1
		lea	(AniSonic01).l,a1
		tst.b	(Super_Sonic_Knux_flag).w
		beq.s	.frame
		andi.w	#1,d1
		lea	(AniSuperSonic01).l,a1

.frame:
		move.b	1(a1,d1.w),mapping_frame(a0)
		rts
; End of function DCRSDK_PeelOutAnimate
