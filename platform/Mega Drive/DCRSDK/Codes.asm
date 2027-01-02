; ===========================================================================
; DCRSDK Edition: AR/GG CODES, on the options screen's CHEATS page
;
; 68000 version of src/dcrsdk_codes.c. The code book is in 'DCRSDK/Codes Data.asm'.
;
; An Action Replay code is written to RAM as each frame of a level or special stage ends.
; A Game Genie code changes the cartridge, which cannot be done here either: where one
; falls, the game's code tests codeon and does what the change would. This build is not
; laid out as the cartridge is, so real Game Genie codes would hit something else in it.
;
; MY CODES has ten Action Replay codes typed in on the options screen. They live in SRAM
; with the rest, and the ones that are on are read as a level or special stage loads.
; ===========================================================================

DCRSDK_CODES_ID =	'G1'		; change this only if the codes are renumbered
MYCODES =		10

; The block in SRAM, and its copy while the options screen is open
CB_bits =		0
CB_choices =		CB_bits+DCRSDK_CODE_BITS
CB_on =			CB_choices+CODE_CHOICES+1	; word ; a bit for each of MY CODES
CB_words =		CB_on+2				; word ; set if it writes a word
CB_mycodes =		CB_words+2			; address and value, words
CB_id =			CB_mycodes+(MYCODES*4)+2
CB_size =		CB_id+4

; =============== S U B R O U T I N E =======================================
; Reads the block to a2, all zero if neither copy is good. Keeps every register but
; interrupts are masked meanwhile.

DCRSDK_ReadCodes:
		movem.l	d0-d7/a0-a3,-(sp)
		move	sr,-(sp)
		move	#$2700,sr
		move.w	(SRAM_mask_interrupts_flag).w,-(sp)
		clr.w	(SRAM_mask_interrupts_flag).w	; so that it does not turn them on
		move.l	a2,-(sp)
		lea	(SRAM_DCRSDK_codes).l,a0
		lea	(SRAM_DCRSDK_codes_backup).l,a1
		moveq	#bytesToWcnt(CB_size),d0
		move.w	#DCRSDK_CODES_ID,d1
		jsr	(Get_From_SRAM).l
		movea.l	(sp)+,a2
		beq.s	.good
		moveq	#0,d1
		moveq	#bytesToLcnt(CB_size),d0

.clear:
		move.l	d1,(a2)+
		dbf	d0,.clear

.good:
		move.w	(sp)+,(SRAM_mask_interrupts_flag).w
		move	(sp)+,sr
		movem.l	(sp)+,d0-d7/a0-a3
		rts
; End of function DCRSDK_ReadCodes

; =============== S U B R O U T I N E =======================================
; The book's codes, once the edition is chosen. None are on in the Original Edition.

DCRSDK_LoadCodes:
		lea	-CB_size(sp),sp
		movea.l	sp,a2
		bsr.s	DCRSDK_ReadCodes
		tst.b	(DCRSDK_options+OPT_EDITION).w
		bne.s	.dcrsdk
		moveq	#0,d1
		moveq	#bytesToLcnt(CB_size),d0

.clear:
		move.l	d1,(a2)+
		dbf	d0,.clear
		movea.l	sp,a2

.dcrsdk:
		lea	(DCRSDK_code_bits).w,a1
		moveq	#DCRSDK_CODE_BITS-1,d0

.bits:
		move.b	(a2)+,(a1)+
		dbf	d0,.bits
		lea	(DCRSDK_code_choices).w,a1
		lea	(DCRSDK_CodeChoices).l,a0
		moveq	#CODE_CHOICES-1,d0

.choice:
		move.b	(a2)+,d1
		lea	(DCRSDK_CodeChoices).l,a3
		adda.w	(a0),a3
		cmp.b	(a3),d1
		blo.s	.inrange
		moveq	#0,d1

.inrange:
		move.b	d1,(a1)+
		addq.w	#4,a0
		dbf	d0,.choice
		lea	CB_size(sp),sp
		rts
; End of function DCRSDK_LoadCodes

; =============== S U B R O U T I N E =======================================
; As a level or special stage loads: the ones of MY CODES that are on. Keeps every register.

DCRSDK_LoadMyCodes:
		movem.l	d0-d3/a0-a2,-(sp)
		lea	-CB_size(sp),sp
		movea.l	sp,a2
		bsr.w	DCRSDK_ReadCodes
		tst.b	(DCRSDK_options+OPT_EDITION).w
		bne.s	.dcrsdk
		clr.w	CB_on(a2)

.dcrsdk:
		move.w	CB_on(a2),d1
		move.w	d1,(DCRSDK_my_any).w
		move.w	CB_words(a2),(DCRSDK_my_words).w
		lea	CB_mycodes(a2),a2
		lea	DCRSDK_MyCodePlaces(pc),a0
		moveq	#0,d0

.next:
		movea.w	(a0)+,a1
		move.l	(a2)+,d2
		btst	d0,d1
		bne.s	.store
		moveq	#0,d2

.store:
		move.l	d2,(a1)
		addq.w	#1,d0
		cmpi.w	#MYCODES,d0
		blo.s	.next
		lea	CB_size(sp),sp
		movem.l	(sp)+,d0-d3/a0-a2
		rts
; End of function DCRSDK_LoadMyCodes

; ---------------------------------------------------------------------------
; No one part of RAM has room to spare for all ten
DCRSDK_MyCodePlaces:
		dc.w (DCRSDK_my_codes_1)&$FFFF, (DCRSDK_my_codes_1+4)&$FFFF, (DCRSDK_my_codes_1+8)&$FFFF
		dc.w (DCRSDK_my_codes_2)&$FFFF, (DCRSDK_my_codes_2+4)&$FFFF, (DCRSDK_my_codes_2+8)&$FFFF
		dc.w (DCRSDK_my_codes_2+$C)&$FFFF, (DCRSDK_my_codes_2+$10)&$FFFF
		dc.w (DCRSDK_my_codes_3)&$FFFF, (DCRSDK_my_codes_3+4)&$FFFF

; =============== S U B R O U T I N E =======================================
; Action Replay codes, each frame of a level or special stage. Keeps every register.

DCRSDK_CodesStageFrame:
		movem.l	d0-d3/a0-a2,-(sp)
		lea	(DCRSDK_CodesStage).l,a0
		bra.s	DCRSDK_CodesWrite

DCRSDK_CodesFrame:
		movem.l	d0-d3/a0-a2,-(sp)
		lea	(DCRSDK_CodesLevel).l,a0

DCRSDK_CodesWrite:
		moveq	#0,d0				; they are the book's first codes
		or.b	(DCRSDK_code_bits).w,d0
		or.b	(DCRSDK_code_bits+1).w,d0
		or.b	(DCRSDK_code_bits+2).w,d0
		beq.s	.mine

.code:
		move.w	(a0)+,d0
		bmi.s	.mine
		move.w	(a0)+,d1
		move.w	d0,d2
		lsr.w	#3,d2
		lea	(DCRSDK_code_bits).w,a1
		btst	d0,(a1,d2.w)
		bne.s	.write
		addq.w	#1,d1
		lsl.w	#2,d1
		adda.w	d1,a0
		bra.s	.code

.write:
		moveq	#-1,d2				; $FFxxxx
		move.w	(a0)+,d2
		movea.l	d2,a1
		move.w	(a0)+,d2
		move.b	d2,(a1)
		dbf	d1,.write
		bra.s	.code
; ---------------------------------------------------------------------------

.mine:
		tst.w	(DCRSDK_my_any).w
		beq.s	.done
		lea	DCRSDK_MyCodePlaces(pc),a0
		moveq	#0,d0

.next:
		movea.w	(a0)+,a2
		move.w	(a2)+,d1
		beq.s	.skip				; off, or empty
		moveq	#-1,d2
		move.w	d1,d2
		movea.l	d2,a1
		move.w	(a2),d2
		move.w	(DCRSDK_my_words).w,d1
		btst	d0,d1
		beq.s	.byte
		move.w	d2,d1
		lsr.w	#8,d1
		move.b	d1,(a1)+

.byte:
		move.b	d2,(a1)

.skip:
		addq.w	#1,d0
		cmpi.w	#MYCODES,d0
		blo.s	.next

.done:
		movem.l	(sp)+,d0-d3/a0-a2
		rts
; End of function DCRSDK_CodesFrame

; =============== S U B R O U T I N E =======================================
; d2 = a CODE_ with choices: returns the word for its choice, or the usual one. Keeps the
; other registers.

DCRSDK_CodeWord:
		move.l	a1,-(sp)
		lea	(DCRSDK_code_choices).w,a1
		andi.w	#$7F,d2
		move.w	d3,-(sp)
		moveq	#0,d3
		move.b	(a1,d2.w),d3
		lsl.w	#3,d2
		add.w	d3,d2
		add.w	d2,d2
		move.w	(sp)+,d3
		lea	(DCRSDK_CodeWords).l,a1
		move.w	(a1,d2.w),d2
		movea.l	(sp)+,a1
		rts
; End of function DCRSDK_CodeWord

; =============== S U B R O U T I N E =======================================
; Whether Sonic, Knuckles or Tails would turn Super now, with a second jump: Z clear if so.
; HasPower is the same whatever turns them (SUPER BUTTON). Trashes d0 and d2.

DCRSDK_SonicCanTransform:
		jsr	(DCRSDK_SuperButtonOn).l
		bne.w	DCRSDK_NotByJumping

DCRSDK_SonicHasPower:
		codeon	CODE_SONIC_SUPER_ANY_TIME
		bne.s	DCRSDK_TransformNow
		codeon	CODE_SONIC_HYPER_ANY_TIME
		bne.s	DCRSDK_TransformNow
		codeon	CODE_SONIC_HYPER_NO_EMERALDS
		bne.s	.rings
		moveq	#CODE_SONIC_SUPER_EMERALDS-CODE_CHOICE,d2
		bsr.w	DCRSDK_CanTransformEmeralds
		beq.s	DCRSDK_TransformNow.done

.rings:
		moveq	#CODE_SONIC_SUPER_RINGS-CODE_CHOICE,d2
		bra.s	DCRSDK_CanTransformRings

DCRSDK_KnuxCanTransform:
		jsr	(DCRSDK_SuperButtonOn).l
		bne.w	DCRSDK_NotByJumping

DCRSDK_KnuxHasPower:
		codeon	CODE_KNUCKLES_SUPER_ANY_TIME
		bne.s	DCRSDK_TransformNow
		codeon	CODE_KNUCKLES_HYPER_ANY_TIME
		bne.s	DCRSDK_TransformNow
		codeon	CODE_KNUCKLES_HYPER_NO_EMERALDS
		bne.s	.rings
		moveq	#CODE_KNUCKLES_SUPER_EMERALDS-CODE_CHOICE,d2
		bsr.s	DCRSDK_CanTransformEmeralds
		beq.s	DCRSDK_TransformNow.done

.rings:
		moveq	#CODE_KNUCKLES_SUPER_RINGS-CODE_CHOICE,d2

DCRSDK_CanTransformRings:
		bsr.w	DCRSDK_CodeWord
		cmp.w	(Ring_count).w,d2
		bls.s	DCRSDK_TransformNow
		moveq	#0,d0
		rts

DCRSDK_TransformNow:
		tst.b	(Update_HUD_timer).w

.done:
		rts
; ---------------------------------------------------------------------------

DCRSDK_TailsCanTransform:
		jsr	(DCRSDK_SuperButtonOn).l
		bne.w	DCRSDK_NotByJumping

DCRSDK_TailsHasPower:
		codeon	CODE_TAILS_HYPER_ANY_TIME
		bne.s	DCRSDK_TransformNow
		codeon	CODE_TAILS_SUPER_ANY_TIME
		bne.s	DCRSDK_TransformNow
		codeon	CODE_TAILS_HYPER_NO_EMERALDS
		bne.s	.rings
		codeon	CODE_TAILS_SUPER_NO_EMERALDS
		bne.s	.rings
		cmpi.b	#7,(Super_emerald_count).w
		bhs.s	.rings
		tst.b	(DCRSDK_options+OPT_SUPER_TAILS).w
		beq.s	DCRSDK_TransformNow.done
		cmpi.b	#7,(Chaos_emerald_count).w	; as Sonic and Knuckles can
		blo.s	DCRSDK_CanTransformEmeralds.no
		tst.b	(Emeralds_converted_flag).w
		bne.s	DCRSDK_CanTransformEmeralds.no

.rings:
		codeon	CODE_TAILS_NO_RINGS
		bne.s	DCRSDK_TransformNow
		cmpi.w	#50,(Ring_count).w
		bhs.s	DCRSDK_TransformNow
		moveq	#0,d0
		rts
; ---------------------------------------------------------------------------

DCRSDK_NotByJumping:
		moveq	#0,d0
		rts
; ---------------------------------------------------------------------------

DCRSDK_CanTransformEmeralds:
		cmpi.b	#7,(Super_emerald_count).w
		bhs.s	.yes
		bsr.w	DCRSDK_CodeWord
		cmp.b	(Chaos_emerald_count).w,d2
		bhi.s	.no
		tst.b	(Emeralds_converted_flag).w
		bne.s	.no

.yes:
		moveq	#1,d0
		rts

.no:
		moveq	#0,d0
		rts
; End of function DCRSDK_SonicCanTransform

; =============== S U B R O U T I N E =======================================
; Z clear if Tails has two forms, Super and Hyper, rather than the game's one

DCRSDK_TailsTwoForms:
		tst.b	(DCRSDK_options+OPT_SUPER_TAILS).w
		bne.s	.done
		codeon	CODE_TAILS_SUPER_NO_EMERALDS
		bne.s	.done
		codeon	CODE_TAILS_SUPER_ANY_TIME

.done:
		rts

; =============== S U B R O U T I N E =======================================
; Carry clear if player a0, who is transforming, turns Hyper

DCRSDK_IsHyper:
		cmpi.b	#ENDLESS_HYPER,(DCRSDK_options+OPT_ENDLESS_EMERALD).w
		beq.s	.done
		cmpi.b	#1,character_id(a0)
		beq.s	.tails
		bhi.s	.knux
		codeon	CODE_SONIC_HYPER_NO_EMERALDS
		bne.s	.hyper
		codeon	CODE_SONIC_HYPER_ANY_TIME
		bne.s	.hyper
		bra.s	.emeralds

.knux:
		codeon	CODE_KNUCKLES_HYPER_NO_EMERALDS
		bne.s	.hyper
		codeon	CODE_KNUCKLES_HYPER_ANY_TIME
		bne.s	.hyper
		bra.s	.emeralds

.tails:
		bsr.s	DCRSDK_TailsTwoForms
		beq.s	.hyper
		codeon	CODE_TAILS_HYPER_NO_EMERALDS
		bne.s	.hyper
		codeon	CODE_TAILS_HYPER_ANY_TIME
		bne.s	.hyper

.emeralds:
		cmpi.b	#7,(Super_emerald_count).w

.done:
		rts
; ---------------------------------------------------------------------------

.hyper:
		tst.b	d0				; carry clear
		rts
; End of function DCRSDK_IsHyper

; =============== S U B R O U T I N E =======================================
; The invincibility music as a character turns Super, unless a code or SUPER THEME keeps the
; level's. Over an invincibility monitor's music, DCRSDK_Soundtrack makes it the level's.

DCRSDK_SuperMusic:
		codeon	CODE_NO_SUPER_MUSIC
		bne.s	.done
		codeon	CODE_NO_INVINCIBILITY_MUSIC
		bne.s	.done
		cmpi.b	#SUPER_THEME_OFF,(DCRSDK_options+OPT_MUS_SUPER).w
		bne.s	.play
		cmpi.b	#mus_Invincibility,(DCRSDK_last_music).w
		bne.s	.done

.play:
		moveq	#signextendB(mus_Invincibility),d0
		jmp	(Play_Music).l

.done:
		rts

; =============== S U B R O U T I N E =======================================
; The HUD's timer: carry set while its frames, (a1), are not yet a second. Keeps every
; register.

DCRSDK_TimerSecond:
		codeon	CODE_TIMER_STOPPED
		bne.s	.never
		codeon	CODE_TIMER_SUPER_FAST
		bne.s	.second
		codeon	CODE_TIMER_DOUBLE_SPEED
		beq.s	.notdouble
		cmpi.b	#30,(a1)
		rts

.notdouble:
		codeon	CODE_TIMER_HALF_SPEED
		beq.s	.nothalf
		cmpi.b	#120,(a1)
		rts

.nothalf:
		codeon	CODE_TIMER_QUARTER_SPEED
		beq.s	.usual
		cmpi.b	#240,(a1)
		rts

.usual:
		cmpi.b	#60,(a1)
		rts

.never:
		move	#1,ccr
		rts

.second:
		tst.b	(a1)				; carry clear
		rts
; End of function DCRSDK_TimerSecond

; =============== S U B R O U T I N E =======================================
; A player's movement on the ground

DCRSDK_KnuxRolls:
		codeon	CODE_KNUCKLES_ROLLS_IN_PLACE
		bne.s	DCRSDK_MoveOnGround.done

DCRSDK_MoveOnGround:
		codeon	CODE_RUN_ON_THE_SPOT
		bne.s	.done
		jmp	(MoveSprite_TestGravity2).l

.done:
		rts

; =============== S U B R O U T I N E =======================================
; MoveSprite's gravity, with a code for less of it on

DCRSDK_LessGravity:
		codeon	CODE_MUCH_LESS_GRAVITY
		bne.s	.much
		codeon	CODE_LESS_GRAVITY
		beq.s	.usual
		addi.w	#$16,y_vel(a0)
		rts

.much:
		addi.w	#$A,y_vel(a0)
		rts

.usual:
		addi.w	#$38,y_vel(a0)
		rts

; =============== S U B R O U T I N E =======================================
; A ring for Player 1. Keeps d0.

DCRSDK_AddRing:
		move.w	d2,-(sp)
		moveq	#CODE_RING_WORTH-CODE_CHOICE,d2
		bsr.w	DCRSDK_CodeWord
		add.w	(Ring_count).w,d2
		cmpi.w	#999,d2
		bls.s	.notmax
		move.w	#999,d2

.notmax:
		move.w	d2,(Ring_count).w
		move.w	(sp)+,d2
		rts

; =============== S U B R O U T I N E =======================================
; Losing rings to a hit

DCRSDK_LoseRings:
		codeon	CODE_HIT_RINGS_TO_99
		bne.s	.to99
		codeon	CODE_KEEP_RINGS_WHEN_HIT
		bne.s	.done
		move.w	#0,(Ring_count).w

.done:
		rts

.to99:
		move.w	#99,(Ring_count).w
		rts

; =============== S U B R O U T I N E =======================================
; Special stage: a closed loop of blue spheres has turned to rings. a2 = the layout

DCRSDK_RedsToRings:
		codeon	CODE_SS_REDS_TO_RINGS
		beq.s	.done
		move.w	#$400-1,d0

.cell:
		cmpi.b	#1,(a2,d0.w)
		bne.s	.other
		move.b	#4,(a2,d0.w)

.other:
		dbf	d0,.cell

.done:
		rts

; =============== S U B R O U T I N E =======================================
; A star post's bonus stage: d1 = its zone, or a1 = its stars

DCRSDK_BonusStage:
		move.w	d2,-(sp)
		moveq	#CODE_BONUS_STAGE-CODE_CHOICE,d2
		bsr.w	DCRSDK_CodeWord
		beq.s	.done
		move.w	d2,d1

.done:
		move.w	(sp)+,d2
		rts

DCRSDK_BonusStageStars:
		tst.b	(DCRSDK_code_choices+CODE_BONUS_STAGE-CODE_CHOICE).w
		beq.s	.done
		lea	(ArtKosM_StarPost_Stars1).l,a1
		cmpi.b	#2,(DCRSDK_code_choices+CODE_BONUS_STAGE-CODE_CHOICE).w
		bne.s	.done
		lea	(ArtKosM_StarPostStars3).l,a1

.done:
		rts

; =============== S U B R O U T I N E =======================================
; Jump heights: d2 = the usual speed, replaced if it is the one a code changes

DCRSDK_JumpHeight:
		cmpi.w	#$680,d2
		bne.s	.done
		moveq	#CODE_SONIC_JUMP_HEIGHT-CODE_CHOICE,d2
		bra.w	DCRSDK_CodeWord

.done:
		rts

; ===========================================================================
; The options screen's part
; ===========================================================================

OM_codes =		OM_page+$700		; the block, for MY CODES
OM_cursor =		OM_codes+CB_size	; word ; the digit being typed
OM_edit_line =		OM_cursor+2		; long ; its line's record
OM_text =		OM_edit_line+4		; a line being put together

; =============== S U B R O U T I N E =======================================
; Opening the screen, and leaving it

DCRSDK_OptionsLoadCodes:
		lea	(OM_codes).l,a2
		bra.w	DCRSDK_ReadCodes

DCRSDK_SaveCodes:
		movem.l	d0-d7/a0-a3/a6,-(sp)
		st	(SRAM_mask_interrupts_flag).w
		lea	(OM_codes+CB_bits).l,a2
		lea	(DCRSDK_code_bits).w,a0
		moveq	#DCRSDK_CODE_BITS-1,d0

.bits:
		move.b	(a0)+,(a2)+
		dbf	d0,.bits
		lea	(DCRSDK_code_choices).w,a0
		moveq	#CODE_CHOICES-1,d0

.choices:
		move.b	(a0)+,(a2)+
		dbf	d0,.choices
		move.w	#DCRSDK_CODES_ID,(OM_codes+CB_id).l
		lea	(OM_codes).l,a2
		lea	(SRAM_DCRSDK_codes).l,a0
		lea	(SRAM_DCRSDK_codes_backup).l,a1
		moveq	#bytesToWcnt(CB_size),d0
		jsr	(Write_SRAM).l
		movem.l	(sp)+,d0-d7/a0-a3/a6
		rts

; =============== S U B R O U T I N E =======================================
; Code d0: a1 = its list of values, as DCRSDK_GetOptionInfo's, and d4 = which it has now.
; Keeps d0.

DCRSDK_GetCode:
		moveq	#0,d4
		move.w	d0,-(sp)
		andi.w	#$FF,d0
		cmpi.w	#CODE_CHOICE,d0
		bhs.s	.choice
		move.w	d0,-(sp)
		lsr.w	#3,d0
		lea	(DCRSDK_code_bits).w,a1
		move.b	(a1,d0.w),d4
		move.w	(sp)+,d0
		andi.w	#7,d0
		lsr.b	d0,d4
		andi.w	#1,d4
		lea	(OptVals_OnOff).l,a1
		move.w	(sp)+,d0
		rts

.choice:
		subi.w	#CODE_CHOICE,d0
		lea	(DCRSDK_code_choices).w,a1
		move.b	(a1,d0.w),d4
		lsl.w	#2,d0
		lea	(DCRSDK_CodeChoices).l,a1
		adda.w	(a1,d0.w),a1
		move.w	(sp)+,d0
		rts
; End of function DCRSDK_GetCode

; =============== S U B R O U T I N E =======================================
; A on code d0: on or off, or its next choice

DCRSDK_StepCode:
		cmpi.w	#CODE_CHOICE,d0
		bhs.s	.choice
		move.w	d0,d1
		lsr.w	#3,d1
		lea	(DCRSDK_code_bits).w,a1
		bchg	d0,(a1,d1.w)
		rts

.choice:
		bsr.s	DCRSDK_GetCode
		addq.b	#1,d4
		cmp.b	(a1),d4
		blo.s	.set
		moveq	#0,d4

.set:
		subi.w	#CODE_CHOICE,d0
		lea	(DCRSDK_code_choices).w,a1
		move.b	d4,(a1,d0.w)
		rts
; End of function DCRSDK_StepCode

; =============== S U B R O U T I N E =======================================
; For the ticker: adds the text of code d0's choice to a2, if it has them

OM_AppendCodeText:
		cmpi.w	#CODE_CHOICE,d0
		blo.s	.done
		bsr.s	DCRSDK_GetCode
		subi.w	#CODE_CHOICE,d0
		lsl.w	#2,d0
		lea	(DCRSDK_CodeChoices).l,a0
		lea	2(a0,d0.w),a1
		adda.w	(a1),a0
		subq.w	#1,d4				; off shows the first one's

.find:
		subq.w	#1,d4
		bmi.s	.found

.skip:
		tst.b	(a0)+
		bpl.s	.skip
		bra.s	.find

.found:
		bra.w	OM_AppendText

.done:
		rts

; =============== S U B R O U T I N E =======================================
; a0 = the line of MY CODES slot d0: its number and code, and a1 = OFF, ON or nothing

OM_MyCodeText:
		movem.l	d0-d3/a2,-(sp)
		lea	(OM_text).l,a2
		moveq	#0,d3
		cmpi.w	#MYCODES-1,d0
		bne.s	.notten
		move.b	#OM_FONT_DIGITS+1,(a2)+
		move.b	#OM_FONT_DIGITS,(a2)+
		bra.s	.numbered

.notten:
		move.b	d3,(a2)+
		move.b	d0,d1
		addi.b	#OM_FONT_DIGITS+1,d1
		move.b	d1,(a2)+

.numbered:
		move.b	d3,(a2)+
		move.w	d0,d1
		lsl.w	#2,d1
		lea	(OM_codes+CB_mycodes).l,a1
		move.l	(a1,d1.w),d2
		beq.s	.empty
		move.b	#$1E+5,(a2)+			; FF
		move.b	#$1E+5,(a2)+
		moveq	#4,d1
		bsr.s	.hex
		move.b	#$1C,(a2)+			; the colon
		move.w	(OM_codes+CB_words).l,d1
		btst	d0,d1
		bne.s	.word
		lsl.l	#8,d2
		moveq	#2,d1
		bra.s	.value

.word:
		moveq	#4,d1

.value:
		bsr.s	.hex
		lea	(OptVals_OnOff+1).l,a1
		move.w	(OM_codes+CB_on).l,d1
		btst	d0,d1
		beq.s	.done

.skipoff:
		tst.b	(a1)+
		bpl.s	.skipoff
		bra.s	.done
; ---------------------------------------------------------------------------

.empty:
		moveq	#13-1,d1

.dash:
		move.b	#OM_GLYPH_TILE+1,(a2)+
		dbf	d1,.dash
		lea	(OM_NoText).l,a1

.done:
		st	(a2)
		lea	(OM_text).l,a0
		movem.l	(sp)+,d0-d3/a2
		rts
; ---------------------------------------------------------------------------
; d1 digits from the top of d2

.hex:
		subq.w	#1,d1

.digit:
		rol.l	#4,d2
		moveq	#$F,d3
		and.b	d2,d3
		cmpi.b	#$A,d3
		blo.s	.number
		addi.b	#$1E-$A-OM_FONT_DIGITS,d3

.number:
		addi.b	#OM_FONT_DIGITS,d3
		move.b	d3,(a2)+
		dbf	d1,.digit
		rts
; End of function OM_MyCodeText

OM_NoText:
		dc.b $FF
		even

; =============== S U B R O U T I N E =======================================
; A on slot d0 of MY CODES: on or off, unless it is empty

OM_SwitchMyCode:
		move.w	d0,d1
		lsl.w	#2,d1
		lea	(OM_codes+CB_mycodes).l,a1
		tst.l	(a1,d1.w)
		beq.s	.done
		move.w	(OM_codes+CB_on).l,d1
		bchg	d0,d1
		move.w	d1,(OM_codes+CB_on).l

.done:
		rts

; ---------------------------------------------------------------------------
; C on MY CODES: typing the slot's code. Left and Right choose a digit, Up and Down change
; it, A swaps a byte for a word, and any other button keeps it.

OM_EditMyCode:
		clr.w	(OM_cursor).l
		move.l	a0,(OM_edit_line).l
		bsr.w	OM_GetMyCode
		tst.l	(a4)
		bne.s	.notempty
		move.l	#$FE200000,(a4)			; a start: Ring_count
		move.w	(OM_codes+CB_words).l,d0
		bset	d5,d0
		move.w	d0,(OM_codes+CB_words).l

.notempty:
		lea	(OM_EditControlsText).l,a0
		bsr.w	OM_DrawFooter

.redraw:
		move.w	(OM_selected).l,d0
		bsr.w	OM_DrawLine
		move.w	(OM_cursor).l,d0		; the digit, in white
		cmpi.w	#4,d0
		blo.s	.inaddress
		addq.w	#1,d0				; past the colon

.inaddress:
		addq.w	#5,d0				; and the FF
		lea	(OM_text).l,a0
		adda.w	d0,a0
		move.b	(a0),d1
		move.b	d1,(OM_text).l
		st	(OM_text+1).l
		addq.w	#OM_NUMBER_COLUMN,d0
		movea.l	(OM_edit_line).l,a1
		moveq	#0,d1
		move.b	OM_RECORD_ROW(a1),d1
		addq.w	#OM_BODY_ROW,d1
		moveq	#0,d2
		moveq	#0,d3
		lea	(OM_text).l,a0
		bsr.w	OM_DrawText

.loop:
		bsr.w	OM_NextFrame
		bsr.w	OM_GetMyCode
		move.b	(Ctrl_1_pressed).w,d0
		or.b	(Ctrl_2_pressed).w,d0
		beq.s	.loop
		btst	#button_A,d0
		bne.s	.size
		move.b	d0,d1
		andi.b	#button_B_mask|button_C_mask|button_start_mask,d1
		bne.w	.finished
		moveq	#5,d2				; the last digit
		move.w	(OM_codes+CB_words).l,d1
		btst	d5,d1
		beq.s	.byte
		moveq	#7,d2

.byte:
		move.w	(OM_cursor).l,d3
		btst	#button_left,d0
		beq.s	.notleft
		subq.w	#1,d3
		bpl.s	.moved
		move.w	d2,d3
		bra.s	.moved

.notleft:
		btst	#button_right,d0
		beq.s	.change
		addq.w	#1,d3
		cmp.w	d2,d3
		bls.s	.moved
		moveq	#0,d3

.moved:
		move.w	d3,(OM_cursor).l
		bra.w	.redraw
; ---------------------------------------------------------------------------

.change:
		moveq	#7,d1				; a word's digits, or the address's
		cmpi.w	#4,d3
		blo.s	.place
		cmpi.w	#5,d2
		bne.s	.place
		moveq	#5,d1

.place:
		sub.w	d3,d1
		lsl.w	#2,d1				; bits below the digit
		move.l	(a4),d4
		ror.l	d1,d4
		move.b	d4,d2
		addq.b	#1,d4
		btst	#button_up,d0
		bne.s	.changed
		subq.b	#2,d4

.changed:
		andi.b	#$F,d4
		andi.b	#$F0,d2
		or.b	d2,d4
		rol.l	d1,d4
		move.l	d4,(a4)
		bra.w	.redraw
; ---------------------------------------------------------------------------

.size:
		move.w	(OM_codes+CB_words).l,d1
		bchg	d5,d1
		move.w	d1,(OM_codes+CB_words).l
		clr.b	2(a4)				; a byte is the low one
		cmpi.w	#5,(OM_cursor).l
		bls.w	.redraw
		move.w	#5,(OM_cursor).l
		bra.w	.redraw
; ---------------------------------------------------------------------------

.finished:
		move.w	(OM_codes+CB_on).l,d1
		bset	d5,d1
		tst.w	(a4)
		bne.s	.used
		clr.l	(a4)
		bclr	d5,d1

.used:
		move.w	d1,(OM_codes+CB_on).l
		moveq	#signextendB(sfx_Switch),d0
		jsr	(Play_SFX).l
		move.w	(OM_selected).l,d0
		bsr.w	OM_DrawLine
		lea	(OM_MyControlsText).l,a0
		bsr.w	OM_DrawFooter
		bra.w	OM_MainLoop

; d5 = the slot, a4 = its code. Trashes d1.
OM_GetMyCode:
		movea.l	(OM_edit_line).l,a4
		moveq	#0,d5
		move.b	OM_RECORD_OPTION(a4),d5
		move.w	d5,d1
		lsl.w	#2,d1
		lea	(OM_codes+CB_mycodes).l,a4
		adda.w	d1,a4
		rts

; =============== S U B R O U T I N E =======================================
; The footer at a0, centred

OM_DrawFooter:
		movem.l	d0-d6/a0-a1/a4,-(sp)
		movea.l	a0,a1
		moveq	#OM_SCREEN_COLUMNS,d0

.length:
		subq.w	#1,d0
		tst.b	(a1)+
		bpl.s	.length
		addq.w	#1,d0
		moveq	#4,d1
		lsr.w	#1,d0
		bcs.s	.half				; half a letter further
		moveq	#0,d1

.half:
		move.w	d1,(H_scroll_buffer+(OM_FOOTER_ROW*8*4)).w
		move.l	a0,-(sp)
		move.w	d0,-(sp)
		lea	(OM_NoText).l,a0		; clear the row first
		moveq	#0,d0
		moveq	#OM_FOOTER_ROW,d1
		moveq	#OM_SCREEN_COLUMNS,d2
		moveq	#0,d3
		bsr.w	OM_DrawText
		move.w	(sp)+,d0
		movea.l	(sp)+,a0
		moveq	#OM_FOOTER_ROW,d1
		moveq	#0,d2
		moveq	#0,d3
		bsr.w	OM_DrawText
		movem.l	(sp)+,d0-d6/a0-a1/a4
		rts
; End of function OM_DrawFooter

; =============== S U B R O U T I N E =======================================
; C with Up or Down (d1 = -1 or 1) on a codes page: d0 = the first code of the group before
; or after line d0's, going round

OM_SkipGroup:
		lea	(OM_lines).l,a1
		move.w	(OM_line_count).l,d2
		tst.w	d1
		bmi.s	.up

.down:
		addq.w	#1,d0
		cmp.w	d2,d0
		bhs.s	.first
		bsr.s	.isheading
		bne.s	.down
		addq.w	#1,d0
		rts

.first:
		moveq	#1,d0
		rts
; ---------------------------------------------------------------------------

.up:
		subq.w	#1,d0
		bsr.s	.isheading
		bne.s	.above
		subq.w	#1,d0				; it was the first of its group
		bpl.s	.above
		move.w	d2,d0
		subq.w	#1,d0

.above:
		bsr.s	.isheading
		beq.s	.group
		subq.w	#1,d0
		bra.s	.above

.group:
		addq.w	#1,d0
		rts
; ---------------------------------------------------------------------------

.isheading:
		move.w	d0,d4
		lsl.w	#2,d4
		movea.l	(a1,d4.w),a0
		cmpi.b	#OM_KIND_HEADING,OM_RECORD_KIND(a0)
		rts
; End of function OM_SkipGroup


	if MOMPASS>1
	if CB_size<>SRAM_DCRSDK_codes_size
		fatal "SRAM_DCRSDK_codes_size should be \{CB_size}"
	endif
	endif
