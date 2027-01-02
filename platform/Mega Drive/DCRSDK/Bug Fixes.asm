; ===========================================================================
; DCRSDK Edition: BUG FIXES, VISUAL FIXES and GIANT RING GLOW
;
; Most fixes are a few lines where the bug is, in sonic3k.asm: search it for OPT_FIX_.
; These are the rest. EGG ROBO HEAD is in Eggrobo.asm.
; ===========================================================================

MUSIC_SUPER_ENDED =	$80			; in DCRSDK_last_music: no song or command has this number

; =============== S U B R O U T I N E =======================================
; Every frame of a level, after the objects.

DCRSDK_FixFrame:
		jsr	(DCRSDK_KnucklesInFront).l
		jsr	(DCRSDK_AmyFrame).l
		cmpi.b	#$D,(Current_zone).w		; the ending and the credits
		bne.s	.notending
		tst.b	(DCRSDK_options+OPT_FIX_ENDING_DEBUG).w
		beq.s	.notending
		clr.w	(Debug_mode_flag).w		; the next level's start sets it again

.notending:
		bra.w	DCRSDK_EggRoboFrame
; End of function DCRSDK_FixFrame

; =============== S U B R O U T I N E =======================================
; Z set if the level's music should come back as invincibility ends: outside a boss
; fight, as in the game, or in one if that was Super or Hyper ending and nothing has
; played since. Never if SUPER THEME is OFF and the level's has been playing. Trashes d0.

DCRSDK_CheckBossMusic:
		cmpi.b	#SUPER_THEME_OFF,(DCRSDK_options+OPT_MUS_SUPER).w
		bne.s	.check
		cmpi.b	#mus_Invincibility,(DCRSDK_last_music).w
		bne.s	.done

.check:
		tst.b	(Boss_flag).w
		beq.s	.done
		cmpi.b	#MUSIC_SUPER_ENDED,(DCRSDK_last_music).w
		bne.s	.done
		tst.b	(DCRSDK_options+OPT_FIX_SUPER_END_MUSIC).w
		seq	d0
		tst.b	d0

.done:
		rts
; End of function DCRSDK_CheckBossMusic

; =============== S U B R O U T I N E =======================================
; Angel Island act 2 from a star post: the left limit its events have already set.

DCRSDK_AIZ2CameraLock:
		tst.b	(DCRSDK_options+OPT_FIX_AIZ2_CAMERA).w
		beq.s	.done
		cmpi.w	#1,(Current_zone_and_act).w
		bne.s	.done
		cmpi.w	#1,(Apparent_zone_and_act).w	; not after the fire, still in act 1
		bne.s	.done
		move.b	(Dynamic_resize_routine).w,d0
		move.w	#$3F80,d1
		cmpi.b	#$1C,d0
		bhs.s	.set
		move.w	#$3B80,d1
		cmpi.b	#$1A,d0
		bhs.s	.set
		move.w	#$1040,d1
		cmpi.b	#$16,d0				; $12 on are Knuckles'
		bhs.s	.set
		move.w	#$F50,d1
		cmpi.b	#$10,d0
		bhi.s	.done
		cmpi.b	#6,d0
		blo.s	.done

.set:
		move.w	d1,(Camera_min_X_pos).w
		move.w	d1,(Camera_target_min_X_pos).w
		move.w	d1,(Camera_min_X_pos_P2).w

.done:
		rts
; End of function DCRSDK_AIZ2CameraLock

; =============== S U B R O U T I N E =======================================
; An invisible block or spikes about to start: Z set if it seals a secret room which
; is to be open. Its respawn flag stays set, so it does not come back.

DCRSDK_SecretRoomWall:
		tst.b	(DCRSDK_options+OPT_FIX_SECRET_ROOMS).w
		beq.s	.no
		lea	.walls(pc),a1

.next:
		move.w	(a1)+,d0
		bmi.s	.no
		move.l	(a1)+,d1
		cmp.w	(Current_zone_and_act).w,d0
		bne.s	.next
		cmp.w	y_pos(a0),d1
		bne.s	.next
		swap	d1
		cmp.w	x_pos(a0),d1
		bne.s	.next
		rts
; ---------------------------------------------------------------------------

.no:
		moveq	#1,d0
		rts
; ---------------------------------------------------------------------------
; Level, X and Y

.walls:
		dc.w  $900,  $8D8,  $5C8		; right of the first Spin Dash elevator
		dc.w  $900, $12D8,  $748		; right of the elevator after the driller
		dc.w  $B00, $15B1,  $790		; spikes at the top of the first wide elevator
		dc.w  $B00, $15D0,  $800		; the block behind them
		dc.w -1
; End of function DCRSDK_SecretRoomWall

; =============== S U B R O U T I N E =======================================
; With the level's layout loaded: Lava Reef act 1's third room sits on solid chunks.
; Changes them for the open shaft below.

DCRSDK_OpenSecretRoom:
		cmpi.w	#$900,(Current_zone_and_act).w
		bne.s	.done
		tst.b	(DCRSDK_options+OPT_FIX_SECRET_ROOMS).w
		beq.s	.done
		lea	.chunks(pc),a0

.next:
		move.w	(a0)+,d0
		bmi.s	.done
		lea	(Level_layout_main).w,a1
		movea.w	(a1,d0.w),a1
		move.w	(a0)+,d0
		cmp.b	$42(a1),d0
		bne.s	.next
		move.b	#$31,$42(a1)
		bra.s	.next
; ---------------------------------------------------------------------------

.done:
		rts
; ---------------------------------------------------------------------------
; Row, and the chunk that is there

.chunks:
		dc.w $B*4, 8
		dc.w $C*4, 3
		dc.w $D*4, $30
		dc.w -1
; End of function DCRSDK_OpenSecretRoom

; =============== S U B R O U T I N E =======================================
; a1 = the stars above a star post. Their headers give half the size they are, so use
; copies with the right one.

DCRSDK_StarPostStars:
		tst.b	(DCRSDK_options+OPT_FIX_STAR_POST).w
		beq.s	.done
		cmpa.l	#ArtKosM_StarPostStars3,a1
		bne.s	.not3
		lea	Stars3(pc),a1
		rts
; ---------------------------------------------------------------------------

.not3:
		cmpa.l	#ArtKosM_StarPostStars2,a1
		bne.s	.not2
		lea	Stars2(pc),a1
		rts
; ---------------------------------------------------------------------------

.not2:
		lea	Stars1(pc),a1

.done:
		rts
; End of function DCRSDK_StarPostStars

Stars1:		dc.w tiles_to_bytes(6)
		binclude "General/Sprites/Starpost/Starpost Stars 1.kosm",2
		even
Stars2:		dc.w tiles_to_bytes(6)
		binclude "General/Sprites/Starpost/Starpost Stars 2.kosm",2
		even
Stars3:		dc.w tiles_to_bytes(6)
		binclude "General/Sprites/Starpost/Starpost Stars 3.kosm",2
		even

; =============== S U B R O U T I N E =======================================
; The giant ring to a Super Emerald stage: its rainbow, or the glow in the second
; halves of PalSPtr_SSEntry and PalSPtr_SSEntry2, which the game never gets to. a0 =
; the ring.

DCRSDK_GiantRingPalette:
		tst.b	(DCRSDK_options+OPT_GIANT_RING_GLOW).w
		bne.s	.glow
		jmp	(Run_PalRotationScript).l
; ---------------------------------------------------------------------------

.glow:
		moveq	#$E,d0
		and.w	(Level_frame_counter).w,d0	; two frames each
		move.w	d0,d1
		add.w	d0,d0
		add.w	d1,d0
		lea	.colours(pc,d0.w),a1
		move.l	(a1)+,(Normal_palette_line_2+$A).w
		move.w	(a1),(Normal_palette_line_2+$1E).w
		rts
; ---------------------------------------------------------------------------
; The ring's two and its edge's

.colours:
		dc.w $6EE, $0AA, $066
		dc.w $8EE, $0CC, $088
		dc.w $AEE, $6EE, $0AA
		dc.w $CEE, $AEE, $0CC
		dc.w $EEE, $EEE, $EEE
		dc.w $CEE, $AEE, $0CC
		dc.w $AEE, $6EE, $0AA
		dc.w $8EE, $0CC, $088
; End of function DCRSDK_GiantRingPalette

; =============== S U B R O U T I N E =======================================
; SPEED SHOES IN WATER: a0 = a player just out of the water, a4 = his speeds. The game
; gives him his running speed back and never asks if the shoes are still on. The SPEED
; SHOES cheat's never run out, so it has this too. Super's speeds are set after this.

DCRSDK_ShoesOutOfWater:
		tst.b	(DCRSDK_options+OPT_FIX_SHOES_IN_WATER).w
		bne.s	.fixed
		tst.b	(DCRSDK_options+OPT_SPEED_SHOES).w
		beq.s	.done

.fixed:
		btst	#Status_SpeedShoes,status_secondary(a0)
		beq.s	.done
		tst.b	speed_shoes_timer(a0)
		beq.s	.done
		tst.w	(Demo_mode_flag).w		; the demos play as they were recorded
		bne.s	.done
		move.w	#$C00,Max_speed-Max_speed(a4)
		move.w	#$18,Acceleration-Max_speed(a4)
		move.w	#$80,Deceleration-Max_speed(a4)

.done:
		rts
; End of function DCRSDK_ShoesOutOfWater

; =============== S U B R O U T I N E =======================================
; LRZ FALLING ROCKS: a0 = the rocks. Tails is shorter than Sonic, so his wall check
; passes under the rock that stops Sonic: look again at Sonic's height for whoever
; stands on them.

DCRSDK_RocksKeepOutOfWall:
		tst.b	(DCRSDK_options+OPT_FIX_LRZ_ROCKS).w
		beq.s	.done
		movem.l	d0-d7/a0-a4,-(sp)
		move.b	status(a0),d7
		lea	(Player_1).w,a0
		btst	#p1_standing_bit,d7
		beq.s	.second
		bsr.s	.check

.second:
		lea	(Player_2).w,a0
		btst	#p2_standing_bit,d7
		beq.s	.checked
		bsr.s	.check

.checked:
		movem.l	(sp)+,d0-d7/a0-a4

.done:
		rts
; ---------------------------------------------------------------------------

.check:
		moveq	#$13,d4				; Sonic's y_radius
		sub.b	y_radius(a0),d4
		ble.s	.checkdone
		ext.w	d4
		movem.w	d4/d7,-(sp)
		sub.w	d4,y_pos(a0)
		move.b	lrb_solid_bit(a0),d5
		jsr	(CheckRightWallDist).l
		tst.w	d1
		bpl.s	.left
		add.w	d1,x_pos(a0)
		tst.w	x_vel(a0)
		bmi.s	.left				; on his way out of it
		clr.w	x_vel(a0)
		clr.w	ground_vel(a0)

.left:
		move.b	lrb_solid_bit(a0),d5
		jsr	(CheckLeftWallDist).l
		tst.w	d1
		bpl.s	.back
		sub.w	d1,x_pos(a0)
		tst.w	x_vel(a0)
		bpl.s	.back
		clr.w	x_vel(a0)
		clr.w	ground_vel(a0)

.back:
		movem.w	(sp)+,d4/d7
		add.w	d4,y_pos(a0)

.checkdone:
		rts
; End of function DCRSDK_RocksKeepOutOfWall

; =============== S U B R O U T I N E =======================================
; SOZ PILLAR AND WALL: SolidObjectFull for a floating pillar. In act 1 one floats right
; behind the top of a tall wall. The wall's rounded lip moves a player going up it four
; pixels in for a frame, which is just enough to touch the pillar's side, and that takes
; all their speed as walking into it would: they stop dead and slide back down.

DCRSDK_PillarSolid:
		tst.b	(DCRSDK_options+OPT_FIX_SOZ_PILLAR).w
		beq.s	.solid
		lea	(Player_1).w,a1
		bsr.s	.climbing
		move.w	d0,-(sp)
		lea	(Player_2).w,a1
		bsr.s	.climbing
		move.w	d0,-(sp)
		jsr	(SolidObjectFull).l
		lea	(Player_2).w,a1
		move.w	(sp)+,d0
		bsr.s	.keepgoing
		lea	(Player_1).w,a1
		move.w	(sp)+,d0
		bra.s	.keepgoing

.solid:
		jmp	(SolidObjectFull).l
; ---------------------------------------------------------------------------
; d0 = his speed along the ground if he is on a wall and moving up it, or 0

.climbing:
		moveq	#0,d0
		btst	#Status_InAir,status(a1)
		bne.s	.no
		move.b	angle(a1),d0
		addi.b	#$20,d0
		btst	#6,d0
		beq.s	.not
		tst.w	y_vel(a1)
		bpl.s	.not
		move.w	ground_vel(a1),d0
		rts

.not:
		moveq	#0,d0

.no:
		rts
; ---------------------------------------------------------------------------

.keepgoing:
		tst.w	d0
		beq.s	.no
		btst	#Status_InAir,status(a1)
		bne.s	.no
		tst.w	ground_vel(a1)
		bne.s	.no
		move.w	d0,ground_vel(a1)
		bclr	#Status_Push,status(a1)
		rts
; End of function DCRSDK_PillarSolid
