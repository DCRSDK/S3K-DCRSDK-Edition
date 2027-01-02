; ===========================================================================
; DCRSDK Edition: SUPER BUTTON, a button of its own to turn Super and to turn back
;
; 68000 version of src/dcrsdk_super_button.c. A second jump is then always the character's
; own move. In a jump, Y turns player 1 Super on a 6-button pad. A 3-button pad has none to
; spare, so there it is C, after a jump with A or B. The same again turns back, as running out
; of rings does.
; ===========================================================================

; bits of DCRSDK_super_pad
SUPER_HELD =	0				; Y, when the controllers were last read
SUPER_PRESSED =	1				; and it was not the time before
SUPER_BY_C =	2				; a 3-button pad

; =============== S U B R O U T I N E =======================================
; In Poll_Controllers with the line on, after player 1's pad: a1 = its port, which that left
; high. A 6-button pad gives its other buttons the third time the port goes low and high in
; a frame. Trashes d0-d1.

DCRSDK_PollSuperButton:
		move.b	#0,(a1)
		nop
		nop
		move.b	#$40,(a1)
		nop
		nop
		move.b	#0,(a1)
		nop
		nop
		move.b	(a1),d0				; bits 0-3 clear: a 6-button pad
		move.b	#$40,(a1)
		nop
		nop
		move.b	(a1),d1				; bits 0-3: Z, Y, X and Mode, clear if held
		andi.b	#$F,d0
		beq.s	.six
		move.b	#1<<SUPER_BY_C,(DCRSDK_super_pad).w
		rts
; ---------------------------------------------------------------------------

.six:
		moveq	#0,d0
		btst	#1,d1
		bne.s	.set
		moveq	#1<<SUPER_HELD,d0
		btst	#SUPER_HELD,(DCRSDK_super_pad).w
		bne.s	.set
		moveq	#(1<<SUPER_HELD)|(1<<SUPER_PRESSED),d0

.set:
		move.b	d0,(DCRSDK_super_pad).w
		rts
; End of function DCRSDK_PollSuperButton

; =============== S U B R O U T I N E =======================================
; Z clear if the button is what turns them Super now. Trashes d0.

DCRSDK_SuperButtonOn:
		tst.b	(DCRSDK_options+OPT_SUPER_BUTTON).w
		beq.s	.done
		tst.b	(DCRSDK_options+OPT_ENDLESS_EMERALD).w	; always Super: nothing to turn
		bne.s	.no
		tst.w	(Demo_mode_flag).w
		bne.s	.no
		tst.w	(Competition_mode).w
		bne.s	.no
		moveq	#1,d0

.done:
		rts
; ---------------------------------------------------------------------------

.no:
		moveq	#0,d0
		rts
; End of function DCRSDK_SuperButtonOn

; =============== S U B R O U T I N E =======================================
; Each frame, before a player moves. a4 = their speeds. Trashes d0-d2 and a1.

DCRSDK_SuperButton:
		tst.b	(DCRSDK_options+OPT_SUPER_BUTTON).w
		beq.s	.done
		cmpa.w	#Player_1,a0
		bne.s	.done
		bsr.s	DCRSDK_SuperButtonOn
		beq.s	.done
		lea	(Ctrl_1_pressed_logical).w,a1
		cmpi.b	#1,character_id(a0)
		bne.s	.read
		lea	(Ctrl_2_pressed_logical).w,a1	; Tails', by himself too

.read:
		move.b	(a1),d0
		andi.b	#button_A_mask|button_B_mask|button_C_mask,d0
		btst	#Status_InAir,status(a0)
		beq.s	.notjumping
		tst.b	jumping(a0)
		beq.s	.notjumping
		btst	#0,object_control(a0)
		beq.s	.jumping

.notjumping:
		tst.b	d0
		beq.s	.done
		move.b	d0,(DCRSDK_jumped_with).w	; the last press before a jump is the one that began it

.done:
		rts
; ---------------------------------------------------------------------------

.jumping:
		btst	#SUPER_PRESSED,(DCRSDK_super_pad).w
		bne.s	.pressed
		btst	#SUPER_BY_C,(DCRSDK_super_pad).w
		beq.s	.done
		btst	#button_C,d0
		beq.s	.done
		btst	#button_C,(DCRSDK_jumped_with).w
		bne.s	.done
		tst.b	double_jump_flag(a0)		; only the first press: later ones are a flap of Tails'
		bne.s	.done

.pressed:
		cmpi.b	#2,routine(a0)
		bne.s	.done
		tst.b	(Ctrl_1_locked).w
		bne.s	.done
		tst.b	(Update_HUD_timer).w
		beq.s	.done
		move.b	(Super_Sonic_Knux_flag).w,d0
		or.b	(Super_Tails_flag).w,d0
		beq.s	.turn
		cmpi.b	#$C,(Current_zone).w		; the Doomsday: a fall with no way back
		beq.s	.done
		bsr.s	.take
		jmp	(SonicKnux_SuperHyper.revertToNormal).l
; ---------------------------------------------------------------------------

.turn:
		move.b	character_id(a0),d0
		beq.s	.sonic
		tst.b	double_jump_flag(a0)		; not from a flight or a glide
		bne.w	.done
		subq.b	#1,d0
		bne.s	.knuckles
		jsr	(DCRSDK_TailsHasPower).l
		beq.w	.done
		bsr.s	.take
		jmp	(Tails_Transform).l
; ---------------------------------------------------------------------------

.knuckles:
		jsr	(DCRSDK_KnuxHasPower).l
		beq.w	.done
		bsr.s	.take
		jmp	(Knux_Transform).l
; ---------------------------------------------------------------------------

.sonic:
		jsr	(DCRSDK_SonicHasPower).l
		beq.w	.done
		bsr.s	.take
		bclr	#Status_RollJump,status(a0)
		clr.b	(DCRSDK_amy_move).w
		jmp	(Sonic_Transform).l
; ---------------------------------------------------------------------------
; The press is not a jump press as well

.take:
		andi.b	#~(button_A_mask|button_B_mask|button_C_mask)&$FF,(a1)
		rts
; End of function DCRSDK_SuperButton
