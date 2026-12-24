; ===========================================================================
; DCRSDK Edition: Tails Assist
;
; 68000 version of src/dcrsdk_tails_assist.c. Sonic and Tails: hold Up and press
; jump in the air, and Tails flies over and carries Sonic, steered with pad 1.
;
; Tails still moves by his own flight code. This only stands in for his CPU
; control, giving him pad 2 input, and the grab and carry are the game's own
; Tails_Carry_Sonic.
; ===========================================================================

ASSIST_TAKEOFF =	1		; jumping from the ground
ASSIST_APPROACH =	2		; flying over to Sonic
ASSIST_CARRY =		3

ASSIST_JUMP_FRAMES =	8		; how long he holds jump
ASSIST_REACH_X =	$C0		; how near he must be to be called
ASSIST_REACH_Y =	$80
ASSIST_LOST =		$100		; and how far away he gives up
ASSIST_TIRED =		30		; or with this little flight left
ASSIST_FLIGHT =		(8*60)/2	; a full flight, as the game counts it
ASSIST_ABOVE =		$40		; how far above Sonic he aims, less as Sonic rises or falls
ASSIST_SIDE =		$C		; no steering while nearer than this
ASSIST_RISE =		-$200		; fastest climb as he starts to fly

; =============== S U B R O U T I N E =======================================
; Before Sonic's shield moves, when he has pressed jump again in the air. Z clear
; if Tails is on his way, and the press is used up. a0 = Sonic.

DCRSDK_CallTails:
		tst.b	(DCRSDK_options+OPT_TAILS_ASSIST).w
		beq.w	.no
		tst.w	(Demo_mode_flag).w		; the demos were recorded without it
		bne.w	.no
		btst	#button_up,(Ctrl_1_held_logical).w
		beq.w	.no
		cmpa.w	#Player_1,a0
		bne.w	.no
		tst.w	(Player_mode).w
		bne.w	.no
		tst.w	(Competition_mode).w
		bne.w	.no
		tst.w	(Debug_placement_mode).w
		bne.w	.no
		tst.b	(Reverse_gravity_flag).w
		bne.w	.no
		tst.b	(Super_Sonic_Knux_flag).w	; Up and jump is a Hyper Dash
		bmi.w	.no
		tst.b	(Ctrl_1_locked).w
		bne.w	.no
		tst.b	(Ctrl_2_locked).w
		bne.w	.no
		tst.w	(Tails_CPU_idle_timer).w	; someone is using pad 2
		bne.w	.no
		cmpi.w	#6,(Tails_CPU_routine).w	; he is only free while following
		bne.w	.no
		tst.b	(Flying_carrying_Sonic_flag).w
		bne.w	.no
		cmpi.b	#2,routine(a0)
		bne.w	.no
		tst.b	object_control(a0)
		bne.w	.no
		btst	#Status_Underwater,status(a0)
		bne.w	.no
		lea	(Player_2).w,a1
		tst.l	(a1)
		beq.w	.no
		cmpi.b	#2,routine(a1)
		bne.w	.no
		tst.b	object_control(a1)
		bne.w	.no
		btst	#Status_Underwater,status(a1)
		bne.w	.no
		move.w	x_pos(a0),d0
		sub.w	x_pos(a1),d0
		addi.w	#ASSIST_REACH_X,d0
		cmpi.w	#ASSIST_REACH_X*2,d0
		bhs.s	.no
		move.w	y_pos(a0),d0
		sub.w	y_pos(a1),d0
		addi.w	#ASSIST_REACH_Y,d0
		cmpi.w	#ASSIST_REACH_Y*2,d0
		bhs.s	.no

		moveq	#ASSIST_APPROACH,d0
		tst.b	double_jump_flag(a1)		; already flying
		bne.s	.go
		moveq	#ASSIST_TAKEOFF,d0
		btst	#Status_InAir,status(a1)
		beq.s	.go
		cmpi.b	#2,anim(a1)			; he can start to fly from a jump, but not a fall
		bne.s	.no
		tst.b	jumping(a1)
		beq.s	.no
		movem.l	a0-a1,-(sp)
		movea.l	a1,a0
		bsr.s	DCRSDK_AssistTakeFlight
		movem.l	(sp)+,a0-a1
		moveq	#ASSIST_APPROACH,d0

.go:
		move.b	d0,(DCRSDK_assist_state).w
		move.b	#ASSIST_JUMP_FRAMES,(DCRSDK_assist_timer).w
		clr.b	(Flying_picking_Sonic_timer).w	; no wait since he was last let go
		clr.b	(DCRSDK_dropdash_charge).w
		moveq	#1,d0
		rts

.no:
		moveq	#0,d0
		rts
; End of function DCRSDK_CallTails

; =============== S U B R O U T I N E =======================================
; The start of Tails' flight, with his rise held so that he does not shoot off.
; a0 = Tails.

DCRSDK_AssistTakeFlight:
		cmpi.w	#ASSIST_RISE,y_vel(a0)
		bge.s	.slow
		move.w	#ASSIST_RISE,y_vel(a0)

.slow:
		jmp	(Tails_StartFlight).l
; End of function DCRSDK_AssistTakeFlight

; =============== S U B R O U T I N E =======================================
; In place of Tails' CPU control. a0 = Tails, a1 = Sonic. Z clear if it has set
; Ctrl_2_logical, set if the original control should run.

DCRSDK_AssistControl:
		tst.w	(Tails_CPU_idle_timer).w	; pad 2 takes over
		bne.s	.end
		cmpi.w	#6,(Tails_CPU_routine).w	; so does a scene
		bne.s	.end
		cmpi.b	#2,routine(a0)
		bne.s	.end
		cmpi.b	#2,routine(a1)
		bne.s	.end
		cmpi.b	#ASSIST_TAKEOFF,(DCRSDK_assist_state).w
		bne.s	.flying

		; press jump, hold it a moment, then start to fly
		move.w	#((button_A_mask|button_B_mask|button_C_mask)<<8)|button_A_mask|button_B_mask|button_C_mask,(Ctrl_2_logical).w
		subq.b	#1,(DCRSDK_assist_timer).w
		bne.s	.set
		btst	#Status_InAir,status(a0)
		beq.s	.end				; no room to jump
		tst.b	object_control(a0)
		bne.s	.end
		move.l	a1,-(sp)
		bsr.s	DCRSDK_AssistTakeFlight
		movea.l	(sp)+,a1
		move.b	#ASSIST_APPROACH,(DCRSDK_assist_state).w

.set:
		moveq	#1,d0
		rts
; ---------------------------------------------------------------------------
; He goes back to following. If he is still flying he drops as usual.

.end:
		clr.b	(DCRSDK_assist_state).w
		clr.w	(Ctrl_2_logical).w
		moveq	#0,d0
		rts
; ---------------------------------------------------------------------------

.flying:
		tst.b	double_jump_flag(a0)
		beq.s	.end
		tst.b	object_control(a0)
		bne.s	.end
		btst	#Status_Underwater,status(a0)
		bne.s	.end
		cmpi.b	#1,(DCRSDK_options+OPT_TAILS_ASSIST).w
		bne.s	.tires
		move.b	#ASSIST_FLIGHT,double_jump_property(a0)

.tires:
		cmpi.b	#ASSIST_CARRY,(DCRSDK_assist_state).w
		beq.w	.carry
		tst.b	(Flying_carrying_Sonic_flag).w
		bne.w	.grabbed

		; Fly over. d2 = buttons held, d1 = jump if he should flap
		cmpi.b	#ASSIST_TIRED,double_jump_property(a0)
		blo.s	.end
		move.w	x_pos(a1),d0
		sub.w	x_pos(a0),d0
		move.w	d0,d1
		addi.w	#ASSIST_LOST,d1
		cmpi.w	#ASSIST_LOST*2,d1
		bhi.s	.end
		move.w	y_pos(a1),d1
		sub.w	y_pos(a0),d1
		move.w	d1,d2
		addi.w	#ASSIST_LOST,d2
		cmpi.w	#ASSIST_LOST*2,d2
		bhi.s	.end

		; where both will be in 16 frames, so that he eases in
		move.w	x_vel(a0),d3
		asr.w	#4,d3
		sub.w	d3,d0
		move.w	x_vel(a1),d3
		asr.w	#4,d3
		add.w	d3,d0
		moveq	#button_right_mask,d2
		cmpi.w	#ASSIST_SIDE,d0
		bge.s	.height
		moveq	#button_left_mask,d2
		cmpi.w	#-ASSIST_SIDE,d0
		ble.s	.height
		moveq	#0,d2

.height:
		move.w	y_vel(a0),d3
		asr.w	#4,d3
		sub.w	d3,d1
		btst	#button_down,(Ctrl_1_held).w
		beq.s	.above
		addi.w	#ASSIST_ABOVE,d1		; Down: come in lower
		bra.s	.aimed

.above:
		move.w	y_vel(a1),d3
		asr.w	#4,d3
		bpl.s	.falling
		neg.w	d3

.falling:
		subi.w	#ASSIST_ABOVE,d3
		bpl.s	.aimed
		add.w	d3,d1

.aimed:
		tst.w	d1
		bgt.s	.glide
		moveq	#button_A_mask,d1
		bra.s	.input

.glide:
		moveq	#0,d1
		bra.s	.input
; ---------------------------------------------------------------------------

.grabbed:
		move.b	#ASSIST_CARRY,(DCRSDK_assist_state).w
		clr.b	(DCRSDK_assist_timer).w		; set once the Up that called him is let go

.carry:
		tst.b	(Flying_carrying_Sonic_flag).w
		beq.w	.end				; let go: jump, a wall, landing or a hit
		moveq	#0,d1
		moveq	#0,d2
		tst.b	(Ctrl_1_locked).w
		bne.s	.input				; the act is over: glide down
		move.w	(Ctrl_1).w,d0			; held, then pressed
		move.w	d0,d2
		lsr.w	#8,d2
		btst	#button_up,d2
		bne.s	.up
		st	(DCRSDK_assist_timer).w

.up:
		move.b	(DCRSDK_options+OPT_TAILS_ASSIST_STYLE).w,d3
		beq.s	.upclimbs			; SONIC 3: Up climbs
		btst	#button_down,d2
		bne.s	.notjump
		andi.b	#button_A_mask|button_B_mask|button_C_mask,d0
		beq.s	.notjump
		moveq	#button_A_mask,d1		; HYBRID and MANIA: each press of jump

.notjump:
		cmpi.b	#2,d3
		beq.s	.steer				; MANIA: not Up

.upclimbs:
		btst	#button_down,d2
		bne.s	.steer
		btst	#button_up,d2
		beq.s	.steer
		tst.b	(DCRSDK_assist_timer).w
		beq.s	.steer
		moveq	#button_A_mask,d1

.steer:
		andi.b	#button_left_mask|button_right_mask,d2

.input:
		or.b	d1,d2
		move.b	d2,(Ctrl_2_held_logical).w
		move.b	d1,(Ctrl_2_pressed_logical).w
		moveq	#1,d0
		rts
; End of function DCRSDK_AssistControl

; =============== S U B R O U T I N E =======================================
; d0 = pad 1 for Tails_Carry_Sonic, which lets go when a jump button is pressed.
; Keeps a0-a6.

DCRSDK_CarryInput:
		move.w	(Ctrl_1).w,d0
		cmpi.b	#ASSIST_CARRY,(DCRSDK_assist_state).w
		bne.s	.done
		tst.b	(DCRSDK_options+OPT_TAILS_ASSIST_STYLE).w
		beq.s	.done				; SONIC 3: jump lets go
		btst	#button_down+8,d0
		bne.s	.done				; the others need Down too
		andi.b	#~(button_A_mask|button_B_mask|button_C_mask)&$FF,d0

.done:
		rts
; End of function DCRSDK_CarryInput
