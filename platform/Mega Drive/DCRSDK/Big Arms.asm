; ===========================================================================
; DCRSDK Edition: the Big Arm fights at the end of Launch Base act 2
;
; 68000 versions of the additions in src/objects_lbz_final_boss.c, _final2.c, _knux.c
; and _ending.c. Sonic and Tails go on from Beam Rocket to the Big Arm, then to the
; original ending. Each fight is Knuckles' from this game or Sonic 3's, whose code here
; is from s3.asm, under its labels there. The rest is in Obj_LBZFinalBoss2.
; ===========================================================================

BIG_ARM_NO_ROUTE =	0
BIG_ARM_SONIC3 =	1
BIG_ARM_S3K =		2

; =============== S U B R O U T I N E =======================================
; d0 = which Big Arm Sonic or Tails goes on to, with the flags set for it. Not for
; Knuckles. Keeps everything else.

DCRSDK_BigArmRoute:
		cmpi.w	#$601,(Current_zone_and_act).w
		bne.s	.none
		cmpi.w	#2,(Player_mode).w
		bhi.s	.none
		beq.s	.tails
		moveq	#0,d0
		move.b	(DCRSDK_options+OPT_SONIC_ROUTE).w,d0
		rts

.tails:
		moveq	#0,d0
		move.b	(DCRSDK_options+OPT_TAILS_ROUTE).w,d0
		rts

.none:
		moveq	#0,d0
		rts
; End of function DCRSDK_BigArmRoute

; Z set if it is Sonic 3's. Trashes d0.
DCRSDK_IsBigArmS3:
		bsr.s	DCRSDK_BigArmRoute
		subq.w	#BIG_ARM_SONIC3,d0
		rts

; Z set if this Big Arm fights as Sonic 3's does, for Knuckles too. Trashes d0.
DCRSDK_IsBigArmFightS3:
		bsr.s	DCRSDK_IsBigArmS3
		beq.s	.done
		addq.w	#BIG_ARM_SONIC3,d0
		bne.s	.other				; the route's other version
		cmpi.b	#2,(Player_1+character_id).w
		bne.s	.done
		cmpi.b	#1,(DCRSDK_options+OPT_KNUCKLES_TYPE).w

.done:
		rts

.other:
		moveq	#1,d0
		rts

; =============== S U B R O U T I N E =======================================
; Z clear if this fight turns the sky dark. Trashes d0 and d1.

DCRSDK_BigArmDarkSky:
		cmpi.w	#$601,(Current_zone_and_act).w
		bne.s	.no
		bsr.s	DCRSDK_BigArmRoute
		beq.s	.notroute
		moveq	#0,d1				; Sonic
		cmpi.w	#2,(Player_mode).w
		bne.s	.default
		moveq	#1,d1				; Tails

.default:
		tst.b	(DCRSDK_options+OPT_DARK_SKY).w
		bne.s	.choice
		subq.w	#BIG_ARM_SONIC3,d0		; DEFAULT: Sonic 3's routes
		bne.s	.no
		moveq	#1,d0
		rts

.notroute:
		cmpi.b	#2,(Player_1+character_id).w
		bne.s	.no
		tst.b	(DCRSDK_options+OPT_DARK_SKY).w
		beq.s	.no
		moveq	#2,d1				; Knuckles

.choice:
		moveq	#0,d0
		move.b	(DCRSDK_options+OPT_DARK_SKY).w,d0
		move.b	.who(pc,d0.w),d0
		btst	d1,d0
		rts

.no:
		moveq	#0,d0
		rts
; ---------------------------------------------------------------------------
; for each value: bit 0 Sonic, 1 Tails, 2 Knuckles
.who:
		dc.b 0, %001, %010, %011, %100, %111, 0
		even
; End of function DCRSDK_BigArmDarkSky

; =============== S U B R O U T I N E =======================================
; Adds the sky's object if this fight has it: to darken it, or DCRSDK_SkyBack.

DCRSDK_SkyDark:
		moveq	#0,d2

DCRSDK_Sky:
		bsr.s	DCRSDK_BigArmDarkSky
		beq.s	.done
		jsr	(AllocateObjectAfterCurrent).l
		bne.s	.done
		move.l	#loc_517FE_S3,(a1)
		move.b	d2,subtype(a1)

.done:
		rts

DCRSDK_SkyBack:
		moveq	#4,d2
		bra.s	DCRSDK_Sky
; ---------------------------------------------------------------------------

loc_517FE_S3:
		move.l	#loc_5182A_S3,(a0)
		moveq	#0,d0
		move.b	subtype(a0),d0
		movea.l	off_51822_S3(pc,d0.w),a1
		lea	(Palette_rotation_data).w,a2
		move.l	(a1)+,(a2)+
		move.l	(a1)+,(a2)+
		clr.w	(a2)
		move.l	#Go_Delete_Sprite,(Palette_rotation_custom).w
		rts
; ---------------------------------------------------------------------------
off_51822_S3:
		dc.l PalSPtr_LBZFinalBoss2_FadeIn_S3
		dc.l PalSPtr_LBZFinalBoss2_FadeOut_S3
; ---------------------------------------------------------------------------

loc_5182A_S3:
		jmp	(Run_PalRotationScript).l

PalSPtr_LBZFinalBoss2_FadeIn_S3:
		palscriptptr .header, .data
		dc.w 0
.header	palscripthdr	Normal_palette_line_4+$16, 4, 2-1
.data	palscriptdata	16, $ECE, $E8A, $E48, $E46
	palscriptdata	16, $CAC, $C68, $C46, $A44
	palscriptdata	16, $A88, $A46, $824, $622
	palscriptdata	16, $844, $622, $400, $200
	palscriptrun

PalSPtr_LBZFinalBoss2_FadeOut_S3:
		palscriptptr .header, .data
		dc.w 0
.header	palscripthdr	Normal_palette_line_4+$16, 4, 2-1
.data	palscriptdata	16, $844, $622, $400, $200
	palscriptdata	16, $A88, $A46, $824, $622
	palscriptdata	16, $CAC, $C68, $C46, $A44
	palscriptdata	16, $ECE, $E8A, $E48, $E46
	palscriptrun

; ---------------------------------------------------------------------------
; Obj_Song_Fade_Transition from Sonic 3, which waits longer

Obj_Song_Fade_Transition_S3:
		move.w	#2*60,$2E(a0)
		moveq	#signextendB(cmd_FadeOut),d0
		jsr	(Play_Music).l
		move.l	#loc_85B44,(a0)
		jmp	(loc_85B44).l

; =============== S U B R O U T I N E =======================================
; Fades into the Big Arm's music. Z clear if there was no room for it.

DCRSDK_BigArmMusic:
		jsr	(AllocateObject).l
		bne.s	.done
		move.l	#Obj_Song_Fade_Transition_S3,(a1)
		move.b	#mus_FinalBoss,subtype(a1)

.done:
		rts

; =============== S U B R O U T I N E =======================================
; In loc_742A8, before the Big Arm is put above the screen. Z set for Sonic 3's, which
; stays where the ship left it, below the screen.

DCRSDK_BigArmStart:
		bsr.w	DCRSDK_IsBigArmS3
		beq.s	.done
		bsr.w	DCRSDK_BigArmRoute
		beq.s	.knuckles
		bsr.s	DCRSDK_BigArmMusic

.knuckles:
		bsr.w	DCRSDK_SkyDark
		moveq	#1,d0

.done:
		rts

; ---------------------------------------------------------------------------
; Sonic 3's own way for the beaten ship: down off the screen. The Big Arm starts there

loc_4FAEE_S3:
		move.w	y_pos(a0),d0
		addq.w	#1,d0
		move.w	(Camera_Y_pos).w,d1
		addi.w	#$140,d1
		cmp.w	d1,d0
		bcc.s	loc_4FB0A_S3
		move.w	d0,y_pos(a0)
		jmp	(Draw_Sprite).l
; ---------------------------------------------------------------------------

loc_4FB0A_S3:
		bset	#5,$38(a0)
		move.w	(Camera_X_pos).w,d2
		addi.w	#$100,d2
		move.w	d2,x_pos(a0)
		move.w	d1,y_pos(a0)
		bclr	#0,render_flags(a0)
		bclr	#7,art_tile(a0)
		jsr	(AllocateObject).l
		bne.s	loc_4FB46_S3
		move.l	#Obj_LBZFinalBoss2,(a1)
		move.w	x_pos(a0),x_pos(a1)
		move.w	y_pos(a0),y_pos(a1)

loc_4FB46_S3:
		jmp	(Go_Delete_Sprite_2).l
; ---------------------------------------------------------------------------
; It rises back up the screen as his ship, then comes down

loc_50D28_S3:
		subq.w	#1,y_pos(a0)
		move.w	(Camera_Y_pos).w,d0
		subi.w	#$40,d0
		cmp.w	y_pos(a0),d0
		bcc.s	loc_50D3C_S3
		rts
; ---------------------------------------------------------------------------

loc_50D3C_S3:
		move.b	#4,routine(a0)
		move.w	#$9F,$2E(a0)
		move.l	#loc_74314,$34(a0)
		bsr.w	DCRSDK_BigArmMusic
		bra.w	DCRSDK_SkyDark

; =============== S U B R O U T I N E =======================================
; As its slam lands. Z set to hurt the player even if invincible, else the flags are
; those of the original test for that.

DCRSDK_BigArmSlam:
		btst	#Status_Invincible,(Player_1+status_secondary).w
		beq.s	.done
		cmpi.b	#1,(DCRSDK_options+OPT_SUPER_SLAM).w
		beq.s	.throw				; S3&K
		bhi.s	.hurt				; SONIC 3
		movem.l	d0,-(sp)
		bsr.w	DCRSDK_IsBigArmFightS3
		movem.l	(sp)+,d0			; keeps the flags

.done:
		rts

.throw:
		btst	#Status_Invincible,(Player_1+status_secondary).w
		rts

.hurt:
		cmp.w	d0,d0
		rts

; =============== S U B R O U T I N E =======================================
; Beaten, on a route. If it was holding Sonic he is thrown clear, or he would sink
; through the floor with it. Then comes the original ending.

DCRSDK_BigArmBeaten:
		jsr	(Restore_PlayerControl).l
		tst.b	$30(a0)
		beq.s	.done
		clr.b	$30(a0)				; the hand lets go
		lea	(Player_1).w,a1
		move.w	#$400,d0
		move.w	x_pos(a1),d1
		cmp.w	x_pos(a0),d1
		bhs.s	.right
		neg.w	d0

.right:
		move.w	d0,x_vel(a1)
		move.w	#-$400,y_vel(a1)
		bset	#Status_InAir,status(a1)
		bclr	#Status_OnObj,status(a1)
		clr.b	jumping(a1)
		clr.b	spin_dash_flag(a1)
		move.b	#2,anim(a1)
		move.b	#2,routine(a1)

.done:
		rts
