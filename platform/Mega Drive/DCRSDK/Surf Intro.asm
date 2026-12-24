; ===========================================================================
; DCRSDK Edition: Sonic's surfboard opening (INTRO SONIC: SURF)
;
; 68000 version of src/dcrsdk_intro_surfing.c. The Sonic 3 prototype's opening, whose
; objects are still in Sonic 3's half of the disassembly (Obj_AIZSurfboardIntro in
; s3.asm) but are never used. It joins the Tornado's: Sonic jumps off as usual, surfs back
; in from the left past the Tornado, rides to the beach, jumps off as the board flies
; away and runs into the jungle, where the usual opening goes on.
;
; SURF (S2) has the prototype's art. SURF (S3) has iCloudius's "S3 Surfboard Sprites".
; Sonic, the board and the splash's two pieces have tiles of their own, which their
; frame is loaded into when it changes.
; ===========================================================================

; Variables, in place of Sonic's afterimage's
	phase Intro_history
Surf_opening			ds.w 1		; the Tornado opening's object, until the beach
Surf_tornado			ds.w 1		; the Tornado's
Surf_ease_to			ds.w 1		; from the player
Surf_last_X			ds.w 1		; the player's
Surf_last_sea			ds.w 1
Surf_sea_moved			ds.w 1
Surf_colours			ds.w 3		; Sonic's, which Super Sonic's would replace
Surf_sonic_frame		ds.b 1		; the frames whose art is loaded
Surf_board_frame		ds.b 1
Surf_lower_by			ds.b 1		; in half pixels
Surf_flags			ds.b 1
Surf_puff_clock			ds.b 1
				ds.b 1
	if *>Intro_history_next
		fatal "The surfboard opening's variables do not fit"
	endif
	dephase
SURF_EASING =		0			; Surf_flags
SURF_BOARD_ART =	1
SURF_KNUCKLES =		2
SURF_EMERALD_ART =	3

SURF_S2 =		3			; OPT_INTRO_SONIC values
SURF_S3 =		4

SURF_SONIC_TILE =	$5B8
SURF_SPLASH_TILE =	$694			; 17 tiles for each piece
SURF_BOARD_TILE =	ArtTile_AIZIntroPlane	; once the Tornado has gone
SURF_SPLASH_ART =	Kos_decomp_buffer	; unpacked. Nothing uses it during the ride

SURF_SCROLL =		8			; pixels a frame
SURF_SEA_SHORTER =	$206			; 344 frames on the board, as in the prototype
SURF_ENTER_FROM =	-$120
SURF_PAST_TORNADO =	$40
SURF_RIDE_LOWER =	32			; to pass under the Tornado
SURF_JUMP_OFF_X =	$900
SURF_LAND_Y =		$440
SURF_SLOPE_FROM_X =	$1170			; up to the cave
SURF_SLOPE_TO_X =	$1270
SURF_PUNCH_X =		$13D0
SURF_KNUCKLES_X =	SURF_PUNCH_X-(185*SURF_SCROLL)
SURF_EMERALD_ART_X =	$1100

; =============== S U B R O U T I N E =======================================
; Carry clear if the opening is to be this one, and Z set too with the prototype's art.
; Keeps every register.

DCRSDK_Surfing:
		cmpi.w	#2,(Demo_mode_flag).w		; the prototype's demo
		beq.s	.done
		cmpi.b	#SURF_S2,(DCRSDK_options+OPT_INTRO_SONIC).w

.done:
		rts
; End of function DCRSDK_Surfing

; =============== S U B R O U T I N E =======================================
; The Tornado opening's object once Sonic is off the left of the screen. It still scrolls
; the view and sends the Tornado off, but nothing is drawn. d5 = its routine, a3 = what
; the scroll moves, d6 = where that was.

DCRSDK_SurfFrame:
		cmpi.b	#$16,d5				; it waits there for the surfboard
		beq.s	.scroll
		movem.l	d5-d6/a3,-(sp)
		jsr	(Obj_AIZPlaneIntro).l
		movem.l	(sp)+,d5-d6/a3

.scroll:
		addq.w	#SURF_SCROLL,d6
		move.w	d6,(a3)
		cmpi.b	#$16,d5
		beq.s	DCRSDK_SurfStaySonic.done
		move.b	routine(a0),d7

; d5, d7 = its routine before and after. Sonic does not turn Super.
DCRSDK_SurfStaySonic:
		cmpi.b	#$C,d7
		blo.s	.done
		lea	(Normal_palette+4).w,a1
		lea	(Surf_colours).w,a2
		cmpi.b	#$A,d5
		bne.s	.keep
		move.l	(a1),(a2)
		move.w	4(a1),4(a2)

.keep:
		move.l	(a2)+,(a1)+
		move.w	(a2),(a1)
		clr.b	mapping_frame(a0)
		move.w	#$7FFF,$2E(a0)			; no afterimages
		clr.b	(Super_Sonic_Knux_flag).w
		cmpi.b	#$C,d5
		bne.s	.done
		cmpi.b	#$E,d7
		beq.s	DCRSDK_SurfReturn

.done:
		rts
; End of function DCRSDK_SurfStaySonic

; =============== S U B R O U T I N E =======================================
; Where Super Sonic would fly back in

DCRSDK_SurfReturn:
		jsr	(AllocateObjectAfterCurrent).l
		bne.s	DCRSDK_SurfStaySonic.done
		move.l	#Obj_DCRSDKSurfSonic,(a1)
		move.w	a0,(Surf_opening).w
		clr.w	(Surf_tornado).w
		lea	(Dynamic_object_RAM).w,a2

.search:
		tst.l	(a2)
		beq.s	.next
		cmpi.l	#Map_AIZIntroPlane,mappings(a2)
		beq.s	.found

.next:
		lea	object_size(a2),a2
		cmpa.w	#Dynamic_object_RAM_end,a2
		blo.s	.search
		bra.s	.searched

.found:
		move.w	a2,(Surf_tornado).w

.searched:
		lea	(Player_1).w,a2
		move.w	(Camera_X_pos).w,d0
		addi.w	#160,d0
		move.w	d0,x_pos(a2)
		move.w	d0,(Surf_last_X).w
		addi.w	#SURF_ENTER_FROM,d0
		move.w	d0,x_pos(a1)
		move.w	y_pos(a2),d0
		addi.w	#SURF_RIDE_LOWER-$10,d0
		move.w	d0,y_pos(a1)
		move.w	(Events_fg_1).w,(Surf_last_sea).w
		clr.w	(Surf_sea_moved).w
		move.w	#SURF_PAST_TORNADO,(Surf_ease_to).w
		st	(Surf_sonic_frame).w
		st	(Surf_board_frame).w
		move.b	#SURF_RIDE_LOWER*2,(Surf_lower_by).w
		move.b	#1<<SURF_EASING,(Surf_flags).w
		clr.b	(Surf_puff_clock).w
		move.l	#Map_SurfSonicS2,mappings(a1)
		bsr.w	DCRSDK_Surfing
		beq.s	.prototype
		move.l	#Map_SurfSonicS3,mappings(a1)

.prototype:
		move.w	#$100,priority(a1)		; in front of the Tornado
		move.b	#$20,width_pixels(a1)
		move.b	#$20,height_pixels(a1)
		move.b	#4,render_flags(a1)
		move.w	#make_art_tile(SURF_SONIC_TILE,0,0),art_tile(a1)

		move.l	a0,-(sp)
		movea.l	a1,a0
		moveq	#0,d5
		bsr.s	.splash
		moveq	#1,d5
		bsr.s	.splash
		lea	(ArtNem_SurfSplash).l,a0
		lea	(SURF_SPLASH_ART).w,a4
		jsr	(Nem_Decomp_To_RAM).l
		movea.l	(sp)+,a0
		rts
; ---------------------------------------------------------------------------
; d5 = 0 for the piece at the board's front and 1 for its back

.splash:
		jsr	(AllocateObjectAfterCurrent).l
		bne.s	.nosplash
		move.l	#Obj_DCRSDKSurfSplash,(a1)
		move.l	#Map_SurfSplash,mappings(a1)
		move.b	#$1C,width_pixels(a1)
		move.b	#$20,height_pixels(a1)
		move.b	#4,render_flags(a1)
		move.w	#1,anim(a1)			; and prev_anim
		bset	#0,status(a1)
		move.w	a0,$30(a1)
		st	$38(a1)				; no art yet
		move.b	d5,subtype(a1)
		move.w	#$180,priority(a1)
		move.l	#(8<<16)|$18,$32(a1)
		tst.b	d5
		beq.s	.nosplash
		move.w	#$80,priority(a1)
		move.l	#((-$14&$FFFF)<<16)|$10,$32(a1)

.nosplash:
		rts
; End of function DCRSDK_SurfReturn

; ---------------------------------------------------------------------------
; Sonic on the board, then the player's run

Obj_DCRSDKSurfSonic:
		lea	(Player_1).w,a3
		move.w	x_pos(a3),d3			; d3 = the player
		move.w	(Events_fg_1).w,d4
		tst.b	routine(a0)
		bne.s	.moved
		move.w	d3,d0				; the board moves with him
		sub.w	(Surf_last_X).w,d0
		add.w	d0,x_pos(a0)

.moved:
		moveq	#0,d0				; and the waves with the sea
		move.w	(Surf_last_sea).w,d1
		bpl.s	.nosea
		move.w	d4,d0
		sub.w	d1,d0

.nosea:
		move.w	d0,(Surf_sea_moved).w
		move.w	d3,(Surf_last_X).w
		move.w	d4,(Surf_last_sea).w

		move.w	(Surf_tornado).w,d0
		beq.s	.gone
		movea.w	d0,a1
		tst.l	(a1)
		beq.s	.gone
		cmpi.l	#Map_AIZIntroPlane,mappings(a1)
		beq.s	.step

.gone:
		clr.w	(Surf_tornado).w
		tst.b	(Surf_lower_by).w
		beq.s	.level
		subq.b	#1,(Surf_lower_by).w

.level:
		bset	#SURF_BOARD_ART,(Surf_flags).w
		bne.s	.step
		bsr.w	DCRSDK_Surfing
		bne.s	.step
		lea	PLC_SurfBoard(pc),a1
		jsr	(Load_PLC_Raw).l

.step:
		moveq	#0,d0
		move.b	routine(a0),d0
		move.w	.index(pc,d0.w),d0
		jmp	.index(pc,d0.w)
; ---------------------------------------------------------------------------
.index:
		dc.w Surf_Ride-.index
		dc.w Surf_Jump-.index
		dc.w Surf_Run-.index
; ---------------------------------------------------------------------------

Surf_Ride:
		cmpi.w	#SURF_JUMP_OFF_X,d3
		bhs.w	Surf_JumpOff
		btst	#SURF_EASING,(Surf_flags).w
		beq.s	.ride
		move.w	(Surf_ease_to).w,d0
		sub.w	x_pos(a0),d0
		add.w	d3,d0
		move.w	d0,d2				; d2 = the gap. A twelfth of it closes each frame
		beq.s	.eased
		ext.l	d0
		divs.w	#12,d0
		tst.w	d0
		bne.s	.ease
		moveq	#1,d0
		tst.w	d2
		bpl.s	.ease
		moveq	#-1,d0

.ease:
		add.w	d0,x_pos(a0)

.eased:
		clr.w	x_vel(a0)
		tst.w	(Surf_ease_to).w
		beq.s	.toplayer
		tst.w	(Surf_tornado).w
		bne.s	.ride
		clr.w	(Surf_ease_to).w		; it has gone: back to the player
		bra.s	.ride
; ---------------------------------------------------------------------------

.toplayer:
		tst.w	d2
		bne.s	.ride
		bclr	#SURF_EASING,(Surf_flags).w

; SurfboardIntro_Move
.ride:
		btst	#SURF_EASING,(Surf_flags).w
		bne.s	.height
		moveq	#2,d1
		cmp.w	x_pos(a0),d3
		bhs.s	.right
		neg.w	d1

.right:
		add.w	d1,x_vel(a0)

.height:
		moveq	#0,d2
		lea	SurfFrames_Down(pc),a1
		moveq	#3,d1
		moveq	#0,d0
		move.b	(Surf_lower_by).w,d0
		lsr.w	#1,d0
		add.w	y_pos(a3),d0
		cmp.w	y_pos(a0),d0
		bhs.s	.down
		moveq	#1,d2
		lea	SurfFrames_Up(pc),a1
		moveq	#-4,d1

.down:
		add.w	d1,y_vel(a0)
		jsr	(MoveSprite2).l
		move.w	y_vel(a0),d0
		tst.w	d2
		bne.s	.up
		neg.w	d0

.up:
		addi.w	#$80,d0
		cmpi.w	#$100,d0
		blo.s	.inrange
		move.w	#$100,d0

.inrange:
		lsr.w	#5,d0
		move.b	(a1,d0.w),d0
		addq.b	#1,d0
		move.b	d0,mapping_frame(a0)
		bsr.w	Surf_LoadSonic
		subq.w	#1,$2E(a0)
		bpl.s	.draw
		move.w	#6-1,$2E(a0)
		jsr	(AllocateObjectAfterCurrent).l
		bne.s	.draw
		move.l	#Obj_DCRSDKSurfWaves,(a1)
		move.w	a0,$30(a1)

.draw:
		jmp	(Sprite_OnScreen_Test).l
; ---------------------------------------------------------------------------
SurfFrames_Down:
		dc.b 2, 1, 1, 0, 0, 0, 0, 1, 2, 2
SurfFrames_Up:
		dc.b 3, 4, 4, 4, 5, 5, 5, 4, 3, 3
		even
; ---------------------------------------------------------------------------
; The beach. The board flies off on its own, and so is this from here.

Surf_JumpOff:
		movea.w	(Surf_opening).w,a1
		jsr	(Delete_Referenced_Sprite).l
		move.b	#3,object_control(a3)
		jsr	(AllocateObjectAfterCurrent).l
		bne.s	.noboard
		move.l	#Obj_DCRSDKSurfBoard,(a1)
		move.w	x_pos(a0),x_pos(a1)
		move.w	y_pos(a0),d0
		addi.w	#$C,d0
		move.w	d0,y_pos(a1)
		move.l	#Map_SurfBoardS2,mappings(a1)
		bsr.w	DCRSDK_Surfing
		beq.s	.prototype
		move.l	#Map_SurfBoardS3,mappings(a1)

.prototype:
		move.w	#$80,priority(a1)
		move.b	#$20,width_pixels(a1)
		move.b	#$20,height_pixels(a1)
		move.b	#4,render_flags(a1)
		move.w	#make_art_tile(SURF_BOARD_TILE,0,0),art_tile(a1)
		move.w	#1,anim(a1)			; and prev_anim
		move.w	#$800,x_vel(a1)
		move.w	#-$300,y_vel(a1)

.noboard:
		addq.b	#2,routine(a0)
		move.w	#$800,x_vel(a0)
		move.w	#-$400,y_vel(a0)
		move.w	#1,anim(a0)			; and prev_anim
		subq.w	#5,x_pos(a0)
		move.b	#7,mapping_frame(a0)
		bsr.w	Surf_LoadSonic
		jmp	(Sprite_OnScreen_Test).l
; ---------------------------------------------------------------------------

Surf_Jump:
		addq.w	#SURF_SCROLL,x_pos(a3)
		jsr	(MoveSprite2).l
		addi.w	#$20,y_vel(a0)
		move.w	x_pos(a3),d0
		cmp.w	x_pos(a0),d0
		beq.s	.inplace
		bhi.s	.right
		subq.w	#2,x_pos(a0)

.right:
		addq.w	#1,x_pos(a0)

.inplace:
		tst.w	y_vel(a0)
		bmi.s	.air
		cmpi.w	#SURF_LAND_Y,y_pos(a0)
		blo.s	.air
		addq.b	#2,routine(a0)
		move.w	#SURF_LAND_Y,y_pos(a0)
		clr.w	y_vel(a0)
		move.w	x_pos(a0),x_pos(a3)
		move.w	#SURF_LAND_Y,y_pos(a3)
		move.w	#1,anim(a3)
		move.w	#SURF_SCROLL<<8,ground_vel(a3)
		move.w	#SURF_SCROLL<<8,x_vel(a3)
		clr.w	y_vel(a3)
		st	(Player_prev_frame).w		; his own art again

.air:
		lea	(Ani_SurfSonic).l,a1
		jsr	(Animate_Sprite).l
		bsr.w	Surf_LoadSonic
		jmp	(Sprite_OnScreen_Test).l
; ---------------------------------------------------------------------------

Surf_Run:
		moveq	#0,d0
		cmpi.w	#SURF_SLOPE_FROM_X,d3
		blo.s	.flat
		cmpi.w	#SURF_SLOPE_TO_X,d3
		bhs.s	.flat
		move.w	#-$138,d0

.flat:
		move.w	d0,y_vel(a3)
		move.l	a0,-(sp)
		movea.l	a3,a0
		jsr	(MoveSprite2).l
		jsr	(ObjCheckFloorDist).l		; the jungle's floor is scenery until later on
		cmpi.w	#-16,d1
		ble.s	.nofloor
		cmpi.w	#16,d1
		bge.s	.nofloor
		add.w	d1,y_pos(a0)

.nofloor:
		movea.l	a0,a3
		movea.l	(sp)+,a0
		move.w	x_pos(a3),d3
		cmpi.w	#SURF_KNUCKLES_X,d3
		blo.s	.noknuckles
		bset	#SURF_KNUCKLES,(Surf_flags).w
		bne.s	.noknuckles
		lea	(ChildObjDat_67A78).l,a2
		jsr	(CreateChild6_Simple).l

.noknuckles:
		move.w	(Player_1+x_pos).w,d3
		cmpi.w	#SURF_EMERALD_ART_X,d3
		blo.s	.noemeralds
		bset	#SURF_EMERALD_ART,(Surf_flags).w
		bne.s	.noemeralds
		lea	(ArtKosM_AIZIntroEmeralds).l,a1
		move.w	#tiles_to_bytes(ArtTile_AIZIntroEmeralds),d2
		jsr	(Queue_Kos_Module).l

.noemeralds:
		lea	(Player_1).w,a3
		cmpi.w	#SURF_PUNCH_X,x_pos(a3)
		bhs.s	Surf_Punch

		tst.b	(DCRSDK_options+OPT_SAND_PUFFS).w
		beq.s	.nosand
		move.w	(Camera_X_pos).w,d0
		cmpi.w	#INTRO_BEACH_VIEW_START,d0
		blo.s	.nosand
		cmpi.w	#INTRO_BEACH_VIEW_END,d0
		bhs.s	.nosand
		bchg	#0,(Surf_puff_clock).w		; half as often as Super Sonic's
		bne.s	.nosand
		move.w	x_pos(a3),d5
		sub.w	d0,d5
		addi.w	#128-8,d5
		sub.w	x_pos(a0),d5
		move.w	y_pos(a3),d6
		sub.w	(Camera_Y_pos).w,d6
		addi.w	#128+$14,d6
		sub.w	y_pos(a0),d6
		bsr.w	DCRSDK_SandPuff

.nosand:
		move.l	a0,-(sp)
		lea	(Player_1).w,a0
		jsr	(Animate_Sonic).l
		jsr	(Sonic_Load_PLC).l
		movea.l	(sp)+,a0
		addq.w	#SURF_SCROLL,x_pos(a0)
		clr.b	mapping_frame(a0)		; the player is drawn now
		tst.b	(DCRSDK_options+OPT_EXPANDED_INTROS).w
		beq.s	.done
		move.w	(_unkFAA4).w,d0
		beq.s	.done
		movea.w	d0,a1
		cmpi.l	#CutsceneKnux_AIZ1,(a1)
		bne.s	.done
		move.l	#Obj_DCRSDKIntroKnuckles,(a1)

.done:
		rts
; ---------------------------------------------------------------------------
; loc_67712, without Super Sonic's variables

Surf_Punch:
		st	(Palette_cycle_counters).w
		move.b	#4,routine(a3)
		bset	#Status_InAir,status(a3)
		move.w	#-$400,y_vel(a3)
		move.w	#-$200,x_vel(a3)
		clr.w	ground_vel(a3)
		move.b	#$1A,anim(a3)
		clr.b	object_control(a3)
		clr.w	(Ctrl_1_logical).w
		st	(Ctrl_1_locked).w
		lea	(Pal_AIZIntroEmeralds).l,a1
		lea	(Normal_palette_line_4).w,a2
		moveq	#bytesToLcnt($20),d0

.palette:
		move.l	(a1)+,(a2)+
		dbf	d0,.palette
		lea	(ChildObjDat_67A7E).l,a2
		jsr	(CreateChild6_Simple).l
		jmp	(Go_Delete_Sprite).l

; =============== S U B R O U T I N E =======================================
; Loads the art of the frame that a0 shows, if that is not there already

Surf_LoadSonic:
		moveq	#0,d0
		move.b	mapping_frame(a0),d0
		cmp.b	(Surf_sonic_frame).w,d0
		beq.s	Surf_LoadDone
		move.b	d0,(Surf_sonic_frame).w
		bsr.w	DCRSDK_Surfing
		bne.s	.sonic3
		lea	(DPLC_SurfSonicS2).l,a2
		add.w	d0,d0
		adda.w	(a2,d0.w),a2
		move.w	(a2)+,d5
		subq.w	#1,d5
		bmi.s	Surf_LoadDone
		move.w	#tiles_to_bytes(SURF_SONIC_TILE),d4

.piece:
		moveq	#0,d1
		move.w	(a2)+,d1
		move.w	d1,d3
		lsr.w	#8,d3
		andi.w	#$F0,d3
		addi.w	#$10,d3
		andi.w	#$FFF,d1
		lsl.l	#5,d1
		addi.l	#ArtUnc_SurfSonicS2,d1
		move.w	d4,d2
		add.w	d3,d4
		add.w	d3,d4
		jsr	(Add_To_DMA_Queue).l
		dbf	d5,.piece
		rts
; ---------------------------------------------------------------------------

.sonic3:
		lea	SurfArt_SonicS3(pc),a2
		move.w	#tiles_to_bytes(SURF_SONIC_TILE),d2
		move.l	#ArtUnc_SurfS3,d1

; Frame d0 (from 1) of the list at a2: where its tiles start and end, from the art at d1
Surf_LoadFrame:
		subq.w	#1,d0
		bmi.s	Surf_LoadDone
		add.w	d0,d0
		moveq	#0,d3
		move.w	(a2,d0.w),d3
		move.w	2(a2,d0.w),d4
		sub.w	d3,d4				; d4 = tiles
		lsl.l	#5,d3
		add.l	d3,d1
		move.w	d4,d3
		lsl.w	#4,d3				; in words
		jmp	(Add_To_DMA_Queue).l
; ---------------------------------------------------------------------------

Surf_LoadDone:
		rts
; End of function Surf_LoadSonic

; ---------------------------------------------------------------------------
; Obj_SurfboardWaves

Obj_DCRSDKSurfWaves:
		move.l	#.main,(a0)
		move.l	#Map_AIZIntroWaves,mappings(a0)
		move.w	#$100,priority(a0)
		move.b	#4,render_flags(a0)
		move.b	#$10,height_pixels(a0)
		move.w	#make_art_tile(ArtTile_AIZIntroSprites,0,0),art_tile(a0)
		move.w	#1,anim(a0)			; and prev_anim
		bset	#0,status(a0)
		movea.w	$30(a0),a1
		move.w	x_pos(a1),d0
		subi.w	#$28,d0
		move.w	d0,x_pos(a0)
		move.w	y_pos(a1),d0
		addi.w	#$18,d0
		move.w	d0,y_pos(a0)

.main:
		move.w	(Surf_sea_moved).w,d0
		sub.w	d0,x_pos(a0)
		lea	(Ani_SurfWaves).l,a1
		jsr	(Animate_SpriteIrregularDelay).l
		tst.b	routine(a0)
		beq.s	.draw
		jmp	(Delete_Current_Sprite).l

.draw:
		jmp	(Sprite_OnScreen_Test).l
; ---------------------------------------------------------------------------
; Obj_SurfboardSplash. The front piece shows on the way down a wave and the back one on the
; way up, and for 3 frames more.

Obj_DCRSDKSurfSplash:
		movea.w	$30(a0),a1			; Sonic
		moveq	#0,d0
		move.b	mapping_frame(a1),d0
		cmpi.w	#7,d0				; he has jumped off
		blo.s	.riding
		jmp	(Delete_Current_Sprite).l
; ---------------------------------------------------------------------------

.riding:
		move.w	d0,d3
		add.w	d0,d0
		lea	SurfSplash_Front(pc),a2
		tst.b	subtype(a0)
		beq.s	.front
		lea	SurfSplash_Back(pc),a2

.front:
		adda.w	d0,a2
		lea	$32(a0),a3			; it moves a pixel a frame to its place
		bsr.s	.towards
		add.w	x_pos(a1),d1
		move.w	d1,x_pos(a0)
		bsr.s	.towards
		add.w	y_pos(a1),d1
		move.w	d1,y_pos(a0)

		cmpi.w	#5,d3
		shs	d0				; climbing
		tst.b	subtype(a0)
		beq.s	.compare
		not.b	d0

.compare:
		tst.b	d0
		beq.s	.itsturn
		tst.w	$36(a0)
		beq.s	.hidden
		subq.w	#1,$36(a0)
		bra.s	.show
; ---------------------------------------------------------------------------

.towards:
		move.w	(a3),d1
		move.b	(a2)+,d2
		ext.w	d2
		cmp.w	d1,d2
		beq.s	.there
		bgt.s	.more
		subq.w	#2,d1

.more:
		addq.w	#1,d1

.there:
		move.w	d1,(a3)+

.hidden:
		rts
; ---------------------------------------------------------------------------

.itsturn:
		move.w	#3,$36(a0)

.show:
		lea	(Ani_SurfSplash).l,a1
		jsr	(Animate_SpriteIrregularDelay).l
		moveq	#0,d0
		move.b	mapping_frame(a0),d0
		cmp.b	$38(a0),d0
		beq.s	.loaded
		move.b	d0,$38(a0)
		move.w	#SURF_SPLASH_TILE,d5
		tst.b	subtype(a0)
		beq.s	.tile
		addi.w	#17,d5

.tile:
		move.w	d5,d2
		lsl.w	#5,d2
		add.w	d0,d0
		sub.w	SurfArt_Splash(pc,d0.w),d5
		move.w	d5,art_tile(a0)
		lsr.w	#1,d0
		addq.w	#1,d0
		lea	SurfArt_Splash(pc),a2
		move.l	#SURF_SPLASH_ART&$FFFFFF,d1
		bsr.w	Surf_LoadFrame

.loaded:
		jmp	(Sprite_OnScreen_Test).l
; ---------------------------------------------------------------------------
SurfSplash_Front:
		dc.b   0,$18,  0,$11,  0,$15, -8,$15, -8,$13, -8,$13, -8,$13
SurfSplash_Back:
		dc.b  -8,$12, -8,$12, -8,$12, -8,$12, -8,$12,-$F,$12,-$13,$17
SurfArt_Splash:			; each frame's first tile
		dc.w 0, $A, $18, $29, $3A, $4B, $55, $5C
; ---------------------------------------------------------------------------
; Obj_Surfboard. It flies on, slows and tumbles.

Obj_DCRSDKSurfBoard:
		cmpi.b	#3,anim_frame(a0)
		blo.s	.fast
		tst.w	x_vel(a0)
		beq.s	.fast
		subi.w	#$10,x_vel(a0)

.fast:
		jsr	(MoveSprite2).l
		addi.w	#$20,y_vel(a0)
		lea	(Ani_SurfBoard).l,a1
		jsr	(Animate_SpriteIrregularDelay).l
		clr.b	status(a0)
		moveq	#7,d0
		and.b	anim_frame(a0),d0
		cmpi.b	#4,d0
		blo.s	.upright
		move.b	#3,status(a0)

.upright:
		cmpi.l	#Map_SurfBoardS3,mappings(a0)
		bne.s	.loaded
		moveq	#0,d0
		move.b	mapping_frame(a0),d0
		cmp.b	(Surf_board_frame).w,d0
		beq.s	.loaded
		move.b	d0,(Surf_board_frame).w
		lea	SurfArt_BoardS3(pc),a2
		move.w	#tiles_to_bytes(SURF_BOARD_TILE),d2
		move.l	#ArtUnc_SurfS3,d1
		bsr.w	Surf_LoadFrame

.loaded:
		jmp	(Sprite_OnScreen_Test).l
; ---------------------------------------------------------------------------
PLC_SurfBoard: plrlistheader
		plreq SURF_BOARD_TILE, ArtNem_SurfBoard
PLC_SurfBoard_End

		include "DCRSDK/Surf Data.asm"

Ani_SurfSonic:
		include "General/Sprites/Sonic/Anim - Sonic Surfboard.asm"
Ani_SurfWaves:
		include "General/Sprites/Surfboard/Anim - Surfboard Waves.asm"
Ani_SurfSplash:
		include "General/Sprites/Surfboard/Anim - Surfboard Splash.asm"
Ani_SurfBoard:
		include "General/Sprites/Surfboard/Anim - Surfboard.asm"
Map_SurfSonicS2:
		include "General/Sprites/Sonic/Map - Sonic Surfboarding.asm"
DPLC_SurfSonicS2:
		include "General/Sprites/Sonic/DPLC - Sonic Surfboarding.asm"
Map_SurfSplash:
		include "General/Sprites/Surfboard/Map - Surfboard Splash.asm"
Map_SurfBoardS2:
		include "General/Sprites/Surfboard/Map - Surfboard.asm"
ArtNem_SurfSplash:
		binclude "General/Sprites/Surfboard/Surfboard Splash.nem"
		even
ArtNem_SurfBoard:
		binclude "General/Sprites/Surfboard/Surfboard.nem"
		even
	align $20
ArtUnc_SurfSonicS2:
		binclude "General/Sprites/Sonic/Art/Sonic Surfboarding.unc"
		even
ArtUnc_SurfS3:
		binclude "DCRSDK/Surf Sonic 3.unc"
		even
