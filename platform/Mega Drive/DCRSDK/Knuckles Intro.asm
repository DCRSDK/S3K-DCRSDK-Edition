; ===========================================================================
; DCRSDK Edition: Knuckles' opening in Angel Island
;
; 68000 version of src/dcrsdk_intro_knuckles.c and dcrsdk_knuckles_ship.c. Sonic &
; Knuckles' own opening in Mushroom Hill, played on Angel Island's high ground and
; turned round: he sleeps facing left, Eggrobo comes from the left and leaves that way.
; He runs after it, jumps off the drop and glides down to his usual start, where
; Eggrobo waits by its Egg Mobile. Then play starts, with the title card.
;
; The bomb, the animals' hops and Eggrobo are the original scene's, from loc_63720 on.
; The object that runs it takes the place of its Knuckles, loc_63466.
; ===========================================================================

; Variables, in place of Sonic's afterimage's. Loading a level clears them.
	phase Intro_history
Knux_intro_bomb			ds.w 1		; objects
Knux_intro_eggrobo		ds.w 1
Knux_intro_ship			ds.w 1
Knux_intro_speed		ds.w 1		; the glide's, 8.8
Knux_intro_usual_order		ds.w 1		; the player's priority
Knux_intro_raised		ds.w 1		; how much higher the view is than usual
Knux_intro_usual_front		ds.b 1		; his high priority bit
Knux_intro_look			ds.b 1		; frames left of each
Knux_intro_shock		ds.b 1
Knux_intro_fade			ds.b 1
Knux_intro_jab			ds.b 1		; the place in his animation last seen
Knux_intro_scene_flags		ds.b 1
Knux_intro_landing_flags	ds.b 1
Knux_intro_ship_flags		ds.b 1
	if *>Intro_history_next
		fatal "Knuckles' opening's variables do not fit"
	endif
	dephase

KNUX_BOMB_MOVED =	0			; in Knux_intro_scene_flags
KNUX_EGGROBO_TURNED =	1
KNUX_FLASH_SEEN =	2
KNUX_FLASH_OVER =	3
KNUX_PALETTE_HELD =	4
KNUX_VIEW_LOWERING =	5
KNUX_IN_FRONT =		6

KNUX_ON_START =		0			; in Knux_intro_landing_flags
KNUX_UP =		1
KNUX_IN_STANCE =	2
KNUX_MUSIC_FADING =	3
KNUX_PUNCHED =		4

SHIP_ART =		0			; in Knux_intro_ship_flags
SHIP_HEAD_ART =		1
SHIP_ON_BOARD =		2
SHIP_LEAVING =		3
SHIP_GONE =		4

; The ground is flat from a drop at $1BB8 to about $1C70, then rises. The view is 24
; pixels higher than for a player there, to look up at Eggrobo.
KNUX_START_X =		$1C46
KNUX_START_Y =		$2BF
KNUX_VIEW_X =		$1BA6
KNUX_VIEW_Y =		$247
KNUX_ASLEEP_X =		$1C60
KNUX_ASLEEP_Y =		$2C6
KNUX_BOMB_X =		$1C3E
KNUX_ANIMALS_Y =	$2C0
KNUX_BLOWN_SPEED =	$60			; $100 in the original
KNUX_WAIT_FOR_BOMB =	$EF+7
KNUX_RUN_FRAMES =	80			; before the player takes over
KNUX_JUMP_X =		$1BD0
KNUX_JUMP_FRAMES =	20			; before he glides
KNUX_VIEW_LOWERS_FROM =	$1C60			; down to KNUX_JUMP_X

KNUX_GLIDE_TOP_SPEED =	$500			; a real glide would take 12 seconds, and catch on the ledges
KNUX_GLIDE_SPEED_UP =	4
KNUX_GLIDE_SINK =	$E0
KNUX_RELEASE_X =	$13C4
KNUX_USUAL_START_X =	$13A0

KNUX_WAITING =		5			; his waiting animation, and places in it
KNUX_WAITING_STANCE =	110			; Hidden Palace's fighting stance
KNUX_WAITING_JABS =	142
KNUX_WAITING_JABS_END =	148
KNUX_JAB_TIMER =	8
KNUX_LOOK_FRAMES =	50
KNUX_SHOCK_DELAY =	24
KNUX_CARD_AFTER_FADE =	180			; the music takes 240 to fade

; The ship scene. VRAM is full, so its art goes where the bomb, Eggrobo and the animals
; were, which the level only fills after the title card. Only some of each set is used:
; each one loaded covers the end of the one before.
SHIP_STAND_TILE =	$500
SHIP_RUN_TILE =		$536
SHIP_TILE =		$555
SHIP_HEAD_TILE =	$557
SHIP_X =		$1420
SHIP_Y =		$42D-24
SHIP_COCKPIT_Y =	SHIP_Y-$1C
SHIP_EGGROBO_X =	$13F0
SHIP_EGGROBO_Y =	$42D-26
SHIP_BRING_IN_X =	SHIP_X+$260
SHIP_JUMP_FRAMES =	41

; =============== S U B R O U T I N E =======================================
; Z set if this level is to start with Knuckles' opening. Keeps every register.

DCRSDK_KnucklesWanted:
		tst.b	(DCRSDK_options+OPT_EXPANDED_INTROS).w
		beq.s	.no
		cmpi.w	#3,(Player_mode).w
		bne.s	.done
		tst.w	(Current_zone_and_act).w
		bne.s	.done
		tst.b	(Last_star_post_hit).w
		bne.s	.done
		tst.w	(SK_alone_flag).w
		bne.s	.done
		tst.w	(Competition_mode).w
		bne.s	.done
		tst.w	(Demo_mode_flag).w

.done:
		rts
; ---------------------------------------------------------------------------

.no:
		andi	#$FB,ccr
		rts
; End of function DCRSDK_KnucklesWanted

; =============== S U B R O U T I N E =======================================
; While the level loads, in place of the title card

DCRSDK_KnucklesArt:
		move	#$2700,sr
		move.l	#vdpComm(tiles_to_bytes(ArtTile_Animals1),VRAM,WRITE),(VDP_control_port).l
		lea	(ArtNem_Squirrel).l,a0
		jsr	(Nem_Decomp).l
		move.l	#vdpComm(tiles_to_bytes(ArtTile_Animals2),VRAM,WRITE),(VDP_control_port).l
		lea	(ArtNem_Chicken).l,a0
		jsr	(Nem_Decomp).l
		move	#$2300,sr
		rts
; End of function DCRSDK_KnucklesArt

; ---------------------------------------------------------------------------

Obj_DCRSDKKnucklesIntro:
		moveq	#0,d0
		move.b	routine(a0),d0
		cmpi.b	#$E,d0
		bhs.s	.player
		bsr.w	KnuxIntro_TurnEggrobo
		bsr.w	KnuxIntro_HoldPalette
		moveq	#0,d0
		move.b	routine(a0),d0
		move.w	.index(pc,d0.w),d0
		jsr	.index(pc,d0.w)
		move.w	$42(a0),d0			; which art, as in loc_63466
		beq.s	.lying
		subq.w	#2,d0
		beq.s	.standing
		jsr	(loc_634B8).l
		jmp	(Draw_Sprite).l
; ---------------------------------------------------------------------------

.lying:
		jsr	(loc_6349A).l
		jmp	(Draw_Sprite).l
; ---------------------------------------------------------------------------

.standing:
		jsr	(loc_634AC).l
		jmp	(Draw_Sprite).l
; ---------------------------------------------------------------------------

.player:
		tst.w	(Knux_intro_eggrobo).w
		beq.s	.gone
		bsr.w	KnuxIntro_TurnEggrobo		; still dropping off the ledge

.gone:
		lea	(Player_1).w,a1
		moveq	#0,d0
		move.b	routine(a0),d0
		move.w	.index(pc,d0.w),d0
		jmp	.index(pc,d0.w)
; ---------------------------------------------------------------------------
.index:
		dc.w KnuxIntro_Start-.index
		dc.w KnuxIntro_Asleep-.index
		dc.w KnuxIntro_Startled-.index
		dc.w KnuxIntro_BlownUp-.index
		dc.w KnuxIntro_Falling-.index
		dc.w KnuxIntro_GettingUp-.index
		dc.w KnuxIntro_Running-.index
		dc.w KnuxIntro_PlayerRuns-.index
		dc.w KnuxIntro_PlayerJumps-.index
		dc.w KnuxIntro_PlayerGlides-.index
		dc.w KnuxIntro_PlayerGlidesDown-.index
		dc.w KnuxIntro_PlayerLands-.index
; ---------------------------------------------------------------------------

KnuxIntro_Start:
		move.w	#KNUX_ASLEEP_X,x_pos(a0)
		move.w	#KNUX_ASLEEP_Y,y_pos(a0)
		lea	(ObjSlot_KnuxIntroLay).l,a1
		jsr	(SetUp_ObjAttributesSlotted).l
		bset	#INTRO_FLAG_ON,(Intro_flags).w
		move.w	#KNUX_WAIT_FOR_BOMB,$2E(a0)
		bset	#0,render_flags(a0)		; facing left
		lea	(Player_1).w,a1
		clr.b	mapping_frame(a1)
		move.b	#$83,object_control(a1)		; hidden
		move.w	#KNUX_VIEW_X,(Camera_X_pos).w
		move.w	#KNUX_VIEW_Y,(Camera_Y_pos).w
		st	(Scroll_lock).w
		move.l	(V_int_run_count).w,(RNG_seed).w
		clr.b	(Level_started_flag).w
		clr.b	(_unkFAB8).w
		lea	ChildObjDat_KnuxIntroAnimals(pc),a2
		jsr	(CreateChild6_Simple).l
		lea	(Pal_SKIntroBomb).l,a1

; Palette line 2 becomes the one at a1
KnuxIntro_PaletteLine:
		lea	(Normal_palette_line_2).w,a2
		lea	(Target_palette_line_2).w,a3
		moveq	#bytesToLcnt($20),d0

.copy:
		move.l	(a1),(a2)+
		move.l	(a1)+,(a3)+
		dbf	d0,.copy
		rts
; ---------------------------------------------------------------------------
ChildObjDat_KnuxIntroAnimals:
		dc.w 8-1
		dc.l Obj_DCRSDKKnuxIntroAnimal
; ---------------------------------------------------------------------------

KnuxIntro_Asleep:
		btst	#0,(_unkFAB8).w			; has the bomb landed?
		bne.s	.landed
		subq.w	#1,$2E(a0)
		bne.s	.waiting
		jsr	(AllocateObject).l
		bne.s	.waiting
		move.l	#loc_63790,(a1)
		move.w	a1,(Knux_intro_bomb).w

.waiting:
		move.w	(Knux_intro_bomb).w,d0
		beq.s	.animate
		movea.w	d0,a1
		cmpi.l	#loc_637EC,(a1)			; once it has set itself up
		bne.s	.animate
		bset	#KNUX_BOMB_MOVED,(Knux_intro_scene_flags).w
		bne.s	.animate
		move.w	#KNUX_BOMB_X,x_pos(a1)

.animate:
		lea	(byte_668C3).l,a1
		jmp	(Animate_RawNoSST).l
; ---------------------------------------------------------------------------

.landed:
		move.b	#4,routine(a0)
		move.b	#4,mapping_frame(a0)
		lea	(byte_668C7).l,a1
		jmp	(Set_Raw_Animation).l
; ---------------------------------------------------------------------------

KnuxIntro_Startled:
		btst	#1,(_unkFAB8).w			; has it gone off?
		bne.s	.blast
		jmp	(Animate_RawMultiDelay).l
; ---------------------------------------------------------------------------

.blast:
		move.b	#6,routine(a0)
		move.w	#2,$42(a0)
		move.b	#$8D,mapping_frame(a0)
		move.w	#KNUX_BLOWN_SPEED,x_vel(a0)
		move.w	#-$100,y_vel(a0)

KnuxIntro_BlownUp:
		btst	#2,(_unkFAB8).w			; is Eggrobo here?
		bne.s	.fall
		addq.w	#8,y_vel(a0)
		jmp	(MoveSprite2).l
; ---------------------------------------------------------------------------

.fall:
		move.b	#8,routine(a0)
		move.w	#4,$42(a0)
		move.b	#3,mapping_frame(a0)
		subq.w	#8,y_pos(a0)
		move.b	#$13,y_radius(a0)
		move.w	#KNUX_BLOWN_SPEED,x_vel(a0)
		clr.w	y_vel(a0)

KnuxIntro_Falling:
		jsr	(MoveSprite_LightGravity).l
		jsr	(ObjCheckFloorDist).l
		tst.w	d1
		bpl.s	.done
		add.w	d1,y_pos(a0)
		move.b	#$A,routine(a0)
		move.l	#KnuxIntro_GotUp,$34(a0)
		lea	(byte_668D0).l,a1
		jmp	(Set_Raw_Animation).l

.done:
		rts
; ---------------------------------------------------------------------------

KnuxIntro_GettingUp:
		jmp	(Animate_RawMultiDelay).l
; ---------------------------------------------------------------------------

KnuxIntro_GotUp:
		move.b	#$C,routine(a0)
		move.w	#2,$42(a0)
		move.b	#7,mapping_frame(a0)
		move.w	#KNUX_RUN_FRAMES,$2E(a0)
		clr.l	x_vel(a0)			; and y_vel
		lea	(byte_6682F).l,a1
		jmp	(Set_Raw_Animation).l
; ---------------------------------------------------------------------------

KnuxIntro_Running:
		move.w	x_vel(a0),d0
		subi.w	#$C,d0
		cmpi.w	#-$400,d0
		blt.s	.fastest
		move.w	d0,x_vel(a0)

.fastest:
		jsr	(MoveSprite2).l
		jsr	(ObjCheckFloorDist).l		; he keeps to the slope
		cmpi.w	#-16,d1
		ble.s	.nofloor
		cmpi.w	#16,d1
		bge.s	.nofloor
		add.w	d1,y_pos(a0)

.nofloor:
		jsr	(Animate_RawCheckResult).l
		lea	(Player_1).w,a1			; the view follows the hidden player
		move.w	x_pos(a0),d0
		move.w	d0,x_pos(a1)
		move.w	y_pos(a0),d1
		move.w	d1,y_pos(a1)
		bsr.w	KnuxIntro_LowerView
		move.w	(Camera_X_pos).w,d0
		addi.w	#160,d0
		cmp.w	x_pos(a0),d0
		blo.s	.held
		clr.b	(Scroll_lock).w

.held:
		subq.w	#1,$2E(a0)
		bne.s	.done

; The player takes over, running left. This object is drawn one last frame.
		move.b	#$E,routine(a0)
		lea	(Player_1).w,a1
		move.w	x_vel(a0),d0
		move.w	d0,x_vel(a1)
		move.w	d0,ground_vel(a1)
		clr.w	y_vel(a1)
		clr.b	anim(a1)
		move.b	#1<<Status_Facing,status(a1)
		bset	#0,render_flags(a1)
		clr.b	object_control(a1)
		st	(Ctrl_1_locked).w
		move.w	#button_left_mask<<8,(Ctrl_1_logical).w
		clr.b	(Scroll_lock).w
		clr.b	(Palette_cycle_counters).w
		clr.b	(_unkFAB8).w
		lea	(Pal_AIZ).l,a1
		bra.w	KnuxIntro_PaletteLine
; ---------------------------------------------------------------------------

.done:
		rts
; ---------------------------------------------------------------------------

KnuxIntro_PlayerRuns:
		move.w	x_pos(a1),d0
		move.w	y_pos(a1),d1
		bsr.w	KnuxIntro_LowerView
		cmpi.w	#KNUX_JUMP_X,x_pos(a1)
		bhi.s	.done
		move.w	#((button_left_mask|button_A_mask)<<8)|button_A_mask,(Ctrl_1_logical).w
		move.w	#KNUX_JUMP_FRAMES,$2E(a0)
		addq.b	#2,routine(a0)

.done:
		rts
; ---------------------------------------------------------------------------

KnuxIntro_PlayerJumps:
		subq.w	#1,$2E(a0)
		beq.s	.glide
		move.w	#(button_left_mask|button_A_mask)<<8,(Ctrl_1_logical).w
		cmpi.w	#1,$2E(a0)
		bne.s	.done
		move.w	#button_left_mask<<8,(Ctrl_1_logical).w	; let go

.done:
		rts
; ---------------------------------------------------------------------------

.glide:
		move.w	#((button_left_mask|button_A_mask)<<8)|button_A_mask,(Ctrl_1_logical).w
		addq.b	#2,routine(a0)
		rts
; ---------------------------------------------------------------------------

KnuxIntro_PlayerGlides:
		move.w	#(button_left_mask|button_A_mask)<<8,(Ctrl_1_logical).w
		cmpi.b	#1,double_jump_flag(a1)
		bne.s	KnuxIntro_PlayerJumps.done
		move.b	#$81,object_control(a1)		; drawn, but moved here
		moveq	#signextendB(high_priority>>8),d0
		and.b	art_tile(a1),d0
		move.b	d0,(Knux_intro_usual_front).w
		move.w	priority(a1),(Knux_intro_usual_order).w
		move.w	ground_vel(a1),(Knux_intro_speed).w
		move.b	#$80,double_jump_property(a1)	; left
		bset	#KNUX_IN_FRONT,(Knux_intro_scene_flags).w
		addq.b	#2,routine(a0)

KnuxIntro_PlayerGlidesDown:
		bsr.w	KnuxIntro_KeepInFront
		bsr.w	KnuxShip_Load
		cmpi.w	#SHIP_BRING_IN_X,x_pos(a1)
		bhi.s	.notyet
		tst.w	(Knux_intro_ship).w
		bne.s	.notyet
		movea.l	a1,a3
		jsr	(AllocateObject).l
		bne.s	.noroom
		move.l	#Obj_DCRSDKEggMobile,(a1)
		move.w	a1,(Knux_intro_ship).w
		jsr	(AllocateObject).l
		bne.s	.noroom
		move.l	#Obj_DCRSDKWaitingEggrobo,(a1)

.noroom:
		movea.l	a3,a1

.notyet:
		move.w	(Knux_intro_speed).w,d0
		cmpi.w	#KNUX_GLIDE_TOP_SPEED,d0
		bhs.s	.fastest
		addq.w	#KNUX_GLIDE_SPEED_UP,d0
		move.w	d0,(Knux_intro_speed).w

.fastest:
		move.w	d0,ground_vel(a1)
		neg.w	d0
		move.w	d0,x_vel(a1)
		move.w	#KNUX_GLIDE_SINK,y_vel(a1)
		move.l	a0,-(sp)
		movea.l	a1,a0
		jsr	(MoveSprite2).l
		jsr	(Knuckles_Set_Gliding_Animation).l
		movea.l	a0,a1
		movea.l	(sp)+,a0
		cmpi.w	#KNUX_RELEASE_X,x_pos(a1)
		bhi.s	.done

; Over his start he lets go, and lands on his own
		clr.b	object_control(a1)
		move.b	#2,double_jump_flag(a1)
		move.b	#$21,anim(a1)
		move.b	#1<<Status_InAir,status(a1)
		move.w	x_vel(a1),d0
		asr.w	#2,d0
		move.w	d0,x_vel(a1)
		clr.w	y_vel(a1)
		clr.w	(Ctrl_1_logical).w
		addq.b	#2,routine(a0)

.done:
		rts
; ---------------------------------------------------------------------------

KnuxIntro_PlayerLands:
		bsr.w	KnuxIntro_KeepInFront
		bsr.w	KnuxShip_Load
		tst.b	(Knux_intro_fade).w
		beq.s	.nofade
		subq.b	#1,(Knux_intro_fade).w

.nofade:
		btst	#SHIP_LEAVING,(Knux_intro_ship_flags).w
		beq.s	.playing
		bset	#KNUX_MUSIC_FADING,(Knux_intro_landing_flags).w
		bne.s	.playing
		move.b	#KNUX_CARD_AFTER_FADE,(Knux_intro_fade).w
		moveq	#signextendB(cmd_FadeOut),d0
		jsr	(Play_Music).l

.playing:
		clr.w	(Ctrl_1_logical).w
		bclr	#Status_Facing,status(a1)
		bclr	#0,render_flags(a1)
		btst	#Status_InAir,status(a1)
		bne.w	.done
		bset	#KNUX_ON_START,(Knux_intro_landing_flags).w
		bne.s	.placed
		move.w	#KNUX_USUAL_START_X,x_pos(a1)	; he lands a pixel or two short
		clr.w	x_vel(a1)
		clr.w	ground_vel(a1)

.placed:
		tst.b	double_jump_flag(a1)
		bne.w	.done				; getting up
		tst.w	move_lock(a1)
		bne.w	.done
		bset	#KNUX_UP,(Knux_intro_landing_flags).w
		bne.s	.up
		move.b	#KNUX_LOOK_FRAMES,(Knux_intro_look).w

.up:
		tst.b	(Knux_intro_look).w
		beq.s	.jabbing
		subq.b	#1,(Knux_intro_look).w
		bne.s	.done
		moveq	#signextendB(KNUX_WAITING_JABS),d0
		bra.w	KnuxIntro_WaitFrom
; ---------------------------------------------------------------------------

.jabbing:
		btst	#SHIP_GONE,(Knux_intro_ship_flags).w
		beq.s	.scene
		tst.b	(Knux_intro_fade).w
		beq.s	KnuxIntro_StartPlay

.scene:
		move.b	anim_frame(a1),d1
		btst	#KNUX_IN_STANCE,(Knux_intro_landing_flags).w
		bne.s	.stance
		cmp.b	(Knux_intro_jab).w,d1
		beq.s	.samejab
		move.b	d1,(Knux_intro_jab).w
		move.b	#KNUX_JAB_TIMER,anim_frame_timer(a1)	; longer than in the original

.samejab:
		cmpi.b	#KNUX_WAITING_JABS_END,d1
		blo.s	.done
		bset	#KNUX_IN_STANCE,(Knux_intro_landing_flags).w
		move.b	#KNUX_SHOCK_DELAY,(Knux_intro_shock).w
		moveq	#KNUX_WAITING_STANCE,d0
		bra.w	KnuxIntro_WaitFrom
; ---------------------------------------------------------------------------

.stance:
		cmpi.b	#KNUX_WAITING_JABS,d1
		blo.s	.nojab
		moveq	#KNUX_WAITING_STANCE,d0
		bsr.w	KnuxIntro_WaitFrom

.nojab:
		tst.b	(Knux_intro_shock).w
		beq.s	.done
		subq.b	#1,(Knux_intro_shock).w
		bne.s	.done
		bset	#KNUX_PUNCHED,(Knux_intro_landing_flags).w

.done:
		rts
; ---------------------------------------------------------------------------

KnuxIntro_StartPlay:
		moveq	#0,d0
		bsr.w	KnuxIntro_WaitFrom		; standing
		bclr	#KNUX_IN_FRONT,(Knux_intro_scene_flags).w
		andi.b	#$7F,art_tile(a1)
		move.b	(Knux_intro_usual_front).w,d0
		or.b	d0,art_tile(a1)
		move.w	(Knux_intro_usual_order).w,priority(a1)
		clr.b	(Ctrl_1_locked).w
		bsr.w	DCRSDK_IntroCard
		jsr	(Restore_LevelMusic).l
		jsr	(Remove_From_TrackingSlot).l
		jmp	(Delete_Current_Sprite).l

; =============== S U B R O U T I N E =======================================
; a1 = the player, who waits from place d0 of the animation

KnuxIntro_WaitFrom:
		move.w	#(KNUX_WAITING<<8)|KNUX_WAITING,anim(a1)	; and prev_anim
		move.b	d0,anim_frame(a1)
		clr.b	anim_frame_timer(a1)
		rts
; End of function KnuxIntro_WaitFrom

; =============== S U B R O U T I N E =======================================
; In front of the ledges and leaves on the way down. Plane switchers put him back, so
; this is done again after every object has run. a1 = the player.

DCRSDK_KnucklesInFront:
		btst	#KNUX_IN_FRONT,(Knux_intro_scene_flags).w
		beq.s	KnuxIntro_KeepInFront.done
		tst.w	(Current_zone_and_act).w	; other openings use the same variables
		bne.s	KnuxIntro_KeepInFront.done
		cmpi.l	#Obj_DCRSDKKnucklesIntro,(Dynamic_object_RAM+(object_size*2)).w
		bne.s	KnuxIntro_KeepInFront.done
		lea	(Player_1).w,a1

KnuxIntro_KeepInFront:
		tst.b	art_tile(a1)
		bmi.s	.infront
		clr.b	(Knux_intro_usual_front).w	; a plane switcher did it
		ori.b	#$80,art_tile(a1)

.infront:
		clr.w	priority(a1)

.done:
		rts
; End of function KnuxIntro_KeepInFront

; =============== S U B R O U T I N E =======================================
; d0, d1 = where Knuckles is. The view comes down with him as he runs to the drop, and
; is level when he jumps.

KnuxIntro_LowerView:
		bset	#KNUX_VIEW_LOWERING,(Knux_intro_scene_flags).w
		bne.s	.lowering
		move.w	d1,d2
		subi.w	#$60,d2
		sub.w	(Camera_Y_pos).w,d2
		move.w	d2,(Knux_intro_raised).w

.lowering:
		move.w	(Knux_intro_raised).w,d2
		cmpi.w	#KNUX_VIEW_LOWERS_FROM,d0
		bhs.s	.set
		move.w	d0,d3
		subi.w	#KNUX_JUMP_X,d3
		bhs.s	.above
		moveq	#0,d3

.above:
		mulu.w	d3,d2
		divu.w	#KNUX_VIEW_LOWERS_FROM-KNUX_JUMP_X,d2

.set:
		addi.w	#$60,d2
		move.w	d2,(Distance_from_top).w
		tst.b	(Scroll_lock).w
		beq.s	.done
		cmpi.w	#KNUX_VIEW_LOWERS_FROM,d0
		bhs.s	.done
		sub.w	d2,d1
		move.w	d1,(Camera_Y_pos).w

.done:
		rts
; End of function KnuxIntro_LowerView

; =============== S U B R O U T I N E =======================================
; The blast turns every colour white and back. The level's palette animation is held
; from just before it, so that the plants flash too.

KnuxIntro_HoldPalette:
		btst	#0,(_unkFAB8).w
		beq.s	.done
		btst	#KNUX_FLASH_OVER,(Knux_intro_scene_flags).w
		bne.s	.done
		move.w	(Knux_intro_bomb).w,d0
		beq.s	.search
		movea.w	d0,a1
		cmpi.l	#loc_63846,(a1)
		bne.s	.search
		cmpi.w	#2,$2E(a1)
		bls.s	.flash

.search:
		lea	(Dynamic_object_RAM).w,a1

.object:
		move.l	(a1),d0
		cmpi.l	#loc_85E64,d0
		blo.s	.next
		cmpi.l	#loc_85EF8,d0
		bls.s	.flash

.next:
		lea	object_size(a1),a1
		cmpa.w	#Dynamic_object_RAM_end,a1
		blo.s	.object

		bclr	#KNUX_PALETTE_HELD,(Knux_intro_scene_flags).w
		beq.s	.notheld
		clr.w	(Palette_fade_timer).w

.notheld:
		btst	#KNUX_FLASH_SEEN,(Knux_intro_scene_flags).w
		beq.s	.done
		bset	#KNUX_FLASH_OVER,(Knux_intro_scene_flags).w

.done:
		rts
; ---------------------------------------------------------------------------

.flash:
		bset	#KNUX_FLASH_SEEN,(Knux_intro_scene_flags).w
		bset	#KNUX_PALETTE_HELD,(Knux_intro_scene_flags).w
		bne.s	.done
		move.w	#$8000,(Palette_fade_timer).w
		rts
; End of function KnuxIntro_HoldPalette

; =============== S U B R O U T I N E =======================================
; The original's Eggrobo comes in on the right and leaves that way. This one is mirrored
; as it arrives, and drops off the ledge as it leaves.

KnuxIntro_TurnEggrobo:
		move.w	(Knux_intro_eggrobo).w,d0
		bne.s	.found
		btst	#1,(_unkFAB8).w
		beq.s	.done
		lea	(Dynamic_object_RAM).w,a1

.search:
		cmpi.l	#loc_63A16,(a1)
		beq.s	.here
		lea	object_size(a1),a1
		cmpa.w	#Dynamic_object_RAM_end,a1
		blo.s	.search

.done:
		rts
; ---------------------------------------------------------------------------

.here:
		move.w	a1,(Knux_intro_eggrobo).w
		lea	(Dynamic_object_RAM).w,a2

.part:
		tst.l	(a2)
		beq.s	.nextpart
		cmpi.l	#Map_EggRobo,mappings(a2)
		bne.s	.nextpart
		move.w	#$100,priority(a2)		; in front of the floating platform

.nextpart:
		lea	object_size(a2),a2
		cmpa.w	#Dynamic_object_RAM_end,a2
		blo.s	.part
		move.w	a1,d0

.found:
		movea.w	d0,a1
		cmpi.l	#loc_63A16,(a1)
		beq.s	.flying
		cmpi.l	#loc_63A46,(a1)
		bne.s	.done				; it has gone

.flying:
		bset	#KNUX_EGGROBO_TURNED,(Knux_intro_scene_flags).w
		bne.s	.turned
		move.w	(Camera_X_pos).w,d0
		add.w	d0,d0
		addi.w	#320,d0
		sub.w	x_pos(a1),d0
		move.w	d0,x_pos(a1)
		bset	#0,render_flags(a1)		; facing right, at Knuckles

.turned:
		cmpi.w	#$400,x_vel(a1)
		bne.s	.notleaving
		neg.w	x_vel(a1)

.notleaving:
		cmpi.w	#-$400,x_vel(a1)
		bne.s	.done
		bclr	#0,render_flags(a1)
		addq.w	#2,y_pos(a1)
		rts
; End of function KnuxIntro_TurnEggrobo

; ---------------------------------------------------------------------------
; Four hop round the bomb and four over the rest, squirrels and chickens in turn. Once
; Eggrobo comes they run off to the right.

Obj_DCRSDKKnuxIntroAnimal:
		tst.b	routine(a0)
		bne.s	.hop
		addq.b	#2,routine(a0)
		moveq	#0,d0
		move.b	subtype(a0),d0
		lea	.places(pc),a1
		move.w	(a1,d0.w),x_pos(a0)
		move.w	#KNUX_ANIMALS_Y,y_pos(a0)
		move.l	#($1C1C<<16)|$1C64,$3A(a0)	; it turns back at these
		cmpi.b	#8,d0
		blo.s	.near
		move.l	#($1C00<<16)|$1CA8,$3A(a0)

.near:
		move.l	#Map_Animals2,mappings(a0)
		move.w	#make_art_tile(ArtTile_Animals1,0,0),art_tile(a0)
		move.b	#$C,y_radius(a0)
		btst	#1,d0
		beq.s	.squirrel
		addq.b	#2,routine(a0)
		move.l	#Map_Animals1,mappings(a0)
		move.w	#make_art_tile(ArtTile_Animals2,0,0),art_tile(a0)
		move.b	#$A,y_radius(a0)

.squirrel:
		bset	#2,render_flags(a0)
		move.w	#$200,priority(a0)
		move.b	#$10,width_pixels(a0)
		move.b	#$10,height_pixels(a0)

.hop:
		btst	#2,(_unkFAB8).w
		beq.s	.staying
		move.w	(Camera_X_pos).w,d0
		addi.w	#320+$10,d0
		cmp.w	x_pos(a0),d0
		blo.s	.delete

.staying:
		cmpi.b	#2,routine(a0)
		bne.s	.chicken
		jsr	(loc_63720).l
		bra.s	.hopped
; ---------------------------------------------------------------------------

.chicken:
		jsr	(loc_63750).l

.hopped:
		btst	#2,(_unkFAB8).w
		beq.s	.done
		tst.w	x_vel(a0)
		bpl.s	.done
		neg.w	x_vel(a0)
		bclr	#0,render_flags(a0)

.done:
		rts
; ---------------------------------------------------------------------------

.delete:
		jmp	(Delete_Current_Sprite).l
; ---------------------------------------------------------------------------
.places:
		dc.w $1C20, $1C2C, $1C4C, $1C58, $1C70, $1C80, $1C90, $1C0C

; =============== S U B R O U T I N E =======================================
; Asks for the ship scene's art, once he has glided off the ledge. Keeps a1.

KnuxShip_Load:
		move.l	a1,-(sp)
		bset	#SHIP_ART,(Knux_intro_ship_flags).w
		bne.s	.asked
		lea	PLC_KnuxShip(pc),a1
		jsr	(Load_PLC_Raw).l
		bra.s	.done
; ---------------------------------------------------------------------------

.asked:
		tst.l	(Nem_decomp_queue).w		; the head goes over some of the ship's
		bne.s	.done
		bset	#SHIP_HEAD_ART,(Knux_intro_ship_flags).w
		bne.s	.done
		lea	(ArtKosM_EggRoboHead).l,a1
		move.w	#tiles_to_bytes(SHIP_HEAD_TILE),d2
		jsr	(Queue_Kos_Module).l

.done:
		movea.l	(sp)+,a1
		rts
; End of function KnuxShip_Load

PLC_KnuxShip: plrlistheader
		plreq SHIP_STAND_TILE, ArtNem_EggRoboStand
		plreq SHIP_RUN_TILE, ArtNem_EggRoboRun
		plreq SHIP_TILE, ArtNem_RobotnikShip
PLC_KnuxShip_End

; ---------------------------------------------------------------------------
; Eggrobo on foot, by its ship

Obj_DCRSDKWaitingEggrobo:
		moveq	#0,d0
		move.b	routine(a0),d0
		move.w	.index(pc,d0.w),d0
		jsr	.index(pc,d0.w)
		jmp	(Draw_Sprite).l
; ---------------------------------------------------------------------------
.index:
		dc.w .setup-.index
		dc.w .idle-.index
		dc.w .see-.index
		dc.w .notice-.index
		dc.w .jump-.index
; ---------------------------------------------------------------------------

.setup:
		addq.b	#2,routine(a0)
		move.l	#Map_EggRoboStand,mappings(a0)
		move.w	#make_art_tile(SHIP_STAND_TILE,0,0),art_tile(a0)
		move.w	#$280,priority(a0)
		move.b	#16,width_pixels(a0)
		move.b	#28,height_pixels(a0)
		move.b	#5,render_flags(a0)		; facing the ship
		move.w	#SHIP_EGGROBO_X,x_pos(a0)
		move.w	#SHIP_EGGROBO_Y,y_pos(a0)
		move.w	#10,$2E(a0)
		jmp	(DCRSDK_EggRoboBody).l
; ---------------------------------------------------------------------------

.idle:
		subq.w	#1,$2E(a0)
		bne.s	.still
		move.w	#10,$2E(a0)
		bchg	#0,mapping_frame(a0)

.still:
		btst	#KNUX_UP,(Knux_intro_landing_flags).w
		beq.s	.done
		addq.b	#2,routine(a0)
		move.b	#4,render_flags(a0)		; it sees Knuckles
		clr.b	mapping_frame(a0)

.done:
		rts
; ---------------------------------------------------------------------------

.see:
		btst	#KNUX_PUNCHED,(Knux_intro_landing_flags).w
		beq.s	.done
		addq.b	#2,routine(a0)
		move.b	#2,mapping_frame(a0)
		move.w	#75,$2E(a0)
		moveq	#signextendB(sfx_Bubble),d0
		jmp	(Play_SFX).l
; ---------------------------------------------------------------------------

.notice:
		subq.w	#1,$2E(a0)
		bne.s	.done
		addq.b	#2,routine(a0)
		move.l	#Map_EggRoboRun,mappings(a0)
		move.w	#make_art_tile(SHIP_RUN_TILE,0,0),art_tile(a0)
		move.b	#32,width_pixels(a0)
		move.b	#24,height_pixels(a0)
		move.b	#5,render_flags(a0)
		clr.b	mapping_frame(a0)
		move.w	#((SHIP_X-SHIP_EGGROBO_X)<<8)/SHIP_JUMP_FRAMES,x_vel(a0)
		move.w	#-$520,y_vel(a0)
		moveq	#signextendB(sfx_Jump),d0
		jsr	(Play_SFX).l
		jmp	(DCRSDK_EggRoboBody).l
; ---------------------------------------------------------------------------

.jump:
		addi.w	#$38,y_vel(a0)
		jsr	(MoveSprite2).l
		cmpi.w	#SHIP_X,x_pos(a0)
		blo.s	.short
		clr.w	x_vel(a0)

.short:
		cmpi.w	#$38,y_vel(a0)
		ble.w	.done
		cmpi.w	#SHIP_COCKPIT_Y,y_pos(a0)
		blo.w	.done
		bset	#SHIP_ON_BOARD,(Knux_intro_ship_flags).w
		addq.w	#4,sp				; not drawn again
		jmp	(Delete_Current_Sprite).l

; ---------------------------------------------------------------------------
; The Egg Mobile, parked and ready to leave

Obj_DCRSDKEggMobile:
		moveq	#0,d0
		move.b	routine(a0),d0
		move.w	.index(pc,d0.w),d0
		jsr	.index(pc,d0.w)
		jmp	(Draw_Sprite).l
; ---------------------------------------------------------------------------
.index:
		dc.w .setup-.index
		dc.w .parked-.index
		dc.w .boarded-.index
		dc.w .leaving-.index
; ---------------------------------------------------------------------------

.setup:
		addq.b	#2,routine(a0)
		move.w	#$200,priority(a0)
		move.b	#28,width_pixels(a0)
		move.b	#44,height_pixels(a0)
		move.b	#10,mapping_frame(a0)		; its dome is open
		move.w	#SHIP_X,x_pos(a0)
		move.w	#SHIP_Y,y_pos(a0)
		lea	(a0),a1
		bsr.s	.sprite
		jsr	(AllocateObject).l
		bne.s	.done
		move.l	#Obj_DCRSDKEggMobileFlame,(a1)
		move.w	#$280,priority(a1)
		move.b	#8,width_pixels(a1)
		move.b	#4,height_pixels(a1)
		move.b	#6,mapping_frame(a1)
		bsr.s	.sprite
		jsr	(AllocateObject).l
		bne.s	.done
		move.l	#Obj_DCRSDKEggMobileHead,(a1)
		rts
; ---------------------------------------------------------------------------

.sprite:
		move.l	#Map_RobotnikShip,mappings(a1)
		move.w	#make_art_tile(SHIP_TILE,0,0),art_tile(a1)
		move.b	#5,render_flags(a1)		; facing right
		rts
; ---------------------------------------------------------------------------

.parked:
		btst	#SHIP_ON_BOARD,(Knux_intro_ship_flags).w
		beq.s	.done
		addq.b	#2,routine(a0)
		move.b	#5,mapping_frame(a0)
		move.w	#40,$2E(a0)

.done:
		rts
; ---------------------------------------------------------------------------

.boarded:
		subq.w	#1,$2E(a0)
		bne.s	.done
		addq.b	#2,routine(a0)
		move.w	#28,$2E(a0)			; it rises for this long
		move.w	#-$180,y_vel(a0)
		bset	#SHIP_LEAVING,(Knux_intro_ship_flags).w
		moveq	#signextendB(sfx_BossZoom),d0
		jmp	(Play_SFX).l
; ---------------------------------------------------------------------------

.leaving:
		cmpi.w	#$800,x_vel(a0)
		bhs.s	.fastest
		addi.w	#$18,x_vel(a0)

.fastest:
		tst.w	$2E(a0)
		beq.s	.level
		subq.w	#1,$2E(a0)
		bne.s	.level
		clr.w	y_vel(a0)

.level:
		jsr	(MoveSprite2).l
		move.w	(Camera_X_pos).w,d0
		addi.w	#320+$40,d0
		cmp.w	x_pos(a0),d0
		bhs.s	.done
		bset	#SHIP_GONE,(Knux_intro_ship_flags).w
		addq.w	#4,sp
		jmp	(Delete_Current_Sprite).l
; ---------------------------------------------------------------------------

Obj_DCRSDKEggMobileFlame:
		movea.w	(Knux_intro_ship).w,a1
		cmpi.l	#Obj_DCRSDKEggMobile,(a1)
		bne.s	DCRSDK_EggMobilePartGone
		move.w	x_pos(a1),d0
		subi.w	#$24,d0
		move.w	d0,x_pos(a0)
		move.w	y_pos(a1),y_pos(a0)
		cmpi.b	#6,routine(a1)
		bne.s	.hidden
		btst	#0,(V_int_run_count+3).w	; flickers, as the bosses' does
		bne.s	.hidden
		jmp	(Draw_Sprite).l

.hidden:
		rts
; ---------------------------------------------------------------------------

DCRSDK_EggMobilePartGone:
		jmp	(Delete_Current_Sprite).l
; ---------------------------------------------------------------------------
; Eggrobo's head in the cockpit

Obj_DCRSDKEggMobileHead:
		movea.w	(Knux_intro_ship).w,a1
		cmpi.l	#Obj_DCRSDKEggMobile,(a1)
		bne.s	DCRSDK_EggMobilePartGone
		btst	#SHIP_ON_BOARD,(Knux_intro_ship_flags).w
		beq.s	Obj_DCRSDKEggMobileFlame.hidden
		move.w	x_pos(a1),x_pos(a0)
		move.w	y_pos(a1),d0
		subi.w	#$1C,d0
		move.w	d0,y_pos(a0)
		tst.b	routine(a0)
		bne.s	.draw
		addq.b	#2,routine(a0)
		move.l	#Map_EggRoboHead,mappings(a0)
		move.w	#make_art_tile(SHIP_HEAD_TILE,0,0),art_tile(a0)
		move.w	#$280,priority(a0)		; behind the dome
		move.b	#16,width_pixels(a0)
		move.b	#8,height_pixels(a0)
		move.b	#5,render_flags(a0)
		jsr	(DCRSDK_EggRoboHead).l

.draw:
		jmp	(Draw_Sprite).l
