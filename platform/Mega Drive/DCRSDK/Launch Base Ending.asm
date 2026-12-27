; ===========================================================================
; DCRSDK Edition: LAUNCH BASE ENDING, ORIGINS
;
; 68000 version of src/dcrsdk_lbz_escape.c. Sonic's and Tails' ending in Sonic Origins'
; order: the platform's last explosions, the day coming back, the score tally with the
; Death Egg sinking behind, the score sliding off, Robotnik flying to the Death Egg, the
; platform dropping, and the Death Egg coming down on Angel Island.
;
; Robotnik's flight is Obj_LBZ2UnusedRobotnik, which is in Sonic 3 but never used. There he
; leaves to the left; here everything across is turned round. The Death Egg coming down is
; from Sonic & Knuckles' title screen.
; ===========================================================================

LBZ_DRAWING =		$1000			; bytes of one of Robotnik's six drawings
LBZ_ENDING_VIEW =	$FD			; where in the view the Death Egg rises
KEEP_MUSIC_DEATH_EGG =	2			; DCRSDK_keep_music: the Death Egg comes down before the next level

; Where they are unpacked: the ending has nothing in chunks 1 to $83, nor in $A8 to $DF
RobotnikDrawings =	RAM_start+$100		; 0 to 3
RobotnikDrawing4 =	RAM_start+($A8*$80)
RobotnikDrawing5 =	RobotnikDrawings	; once 0 is done with

; =============== S U B R O U T I N E =======================================
; Z clear for this ending. Trashes no register.

DCRSDK_IsLBZOrigins:
		cmpi.w	#3,(Player_mode).w		; Robotnik is not there with Knuckles
		beq.s	.done
		tst.b	(DCRSDK_options+OPT_LBZ_ENDING).w

.done:
		rts
; End of function DCRSDK_IsLBZOrigins

; =============== S U B R O U T I N E =======================================
; At loc_72B46: straight on, as the tally comes later. a0 = the ending's object

DCRSDK_LBZNoTallyYet:
		clr.b	(End_of_level_flag).w
		move.l	#loc_72BBC,(a0)
		move.w	#$1F,$2E(a0)
		lea	(PLC_BossExplosion).l,a1
		jmp	(Load_PLC_Raw).l
; End of function DCRSDK_LBZNoTallyYet

; =============== S U B R O U T I N E =======================================
; At loc_72C68, with the Death Egg rising: the pose and the tally, as loc_72B46 has them

DCRSDK_LBZTally:
		lea	(Player_1).w,a1
		jsr	(Set_PlayerEndingPose).l
		clr.b	(End_of_level_flag).w
		jsr	(AllocateObject).l
		bne.s	.noresults
		move.l	#Obj_LevelResults,(a1)

.noresults:
		jsr	(AllocateObject).l
		bne.s	.notails
		move.l	#loc_72CFA,(a1)

.notails:
		move.l	#.unpack,(a0)

.done:
		rts
; ---------------------------------------------------------------------------
; Robotnik's drawings, once the score's own art is in so that it does not wait for them

.unpack:
		tst.l	(Kos_module_queue).w
		bne.s	.done
		move.l	#.wait,(a0)
		lea	(ArtKos_RobotnikEscape1).l,a1
		lea	(RobotnikDrawings).l,a2
		jsr	(Queue_Kos).l
		lea	(ArtKos_RobotnikEscape2).l,a1
		lea	(RobotnikDrawing4).l,a2
		jsr	(Queue_Kos).l
		rts
; ---------------------------------------------------------------------------

.wait:
		tst.b	(End_of_level_flag).w
		beq.s	.done
		jsr	(DCRSDK_AllClearPlaying).l
		bne.s	.done
		move.l	#.over,(a0)
		clr.w	$2E(a0)
		rts
; ---------------------------------------------------------------------------
; The score goes off to the left as it slid in, 8 a frame. Then Robotnik, and they turn to look

.over:
		addq.w	#1,$2E(a0)
		move.w	$2E(a0),d0
		cmpi.w	#16,d0
		bhi.s	.gone
		beq.s	.last
		lsl.w	#3,d0
		neg.w	d0
		subq.w	#8,d0
		move.b	d0,(Level_started_flag).w
		rts
; ---------------------------------------------------------------------------

.last:
		clr.b	(Level_started_flag).w

.gone:
		cmpi.w	#40,d0
		blo.s	.done
		bsr.s	DCRSDK_MakeEscape
		moveq	#signextendB(sfx_BossZoom),d0
		jsr	(Play_SFX).l
		jmp	(loc_72C68_Look).l
; End of function DCRSDK_LBZTally

; =============== S U B R O U T I N E =======================================
; Robotnik, in a free place that no object names as its parent: his head from the fight can
; still be there, following whatever is in his ship's old place. Trashes d0-d2/a1-a2

DCRSDK_MakeEscape:
		lea	(Dynamic_object_RAM).w,a1

.next:
		tst.l	(a1)
		bne.s	.used
		lea	(Dynamic_object_RAM).w,a2
		move.w	a1,d1

.follower:
		tst.l	(a2)
		beq.s	.notfollower
		cmp.w	parent3(a2),d1
		beq.s	.used

.notfollower:
		lea	object_size(a2),a2
		cmpa.w	#Dynamic_object_RAM_end,a2
		blo.s	.follower
		move.l	#Obj_DCRSDKEscape,(a1)
		rts
; ---------------------------------------------------------------------------

.used:
		lea	object_size(a1),a1
		cmpa.w	#Dynamic_object_RAM_end-object_size,a1
		bls.s	.next
		rts
; End of function DCRSDK_MakeEscape

; ---------------------------------------------------------------------------
; $1C = frames left of the drawing, $25 = frames until he is shrunk a step more

Obj_DCRSDKEscape:
		lea	ObjDat_DCRSDKEscape(pc),a1
		jsr	(SetUp_ObjAttributes).l
		move.l	#.fly,(a0)
		move.w	#tiles_to_bytes(ArtTile_LBZFinalBoss2),$3A(a0)
		move.b	#$30,$25(a0)
		move.w	(Camera_X_pos).w,d0
		addi.w	#$BC,d0
		move.w	d0,$30(a0)
		move.w	(Camera_Y_pos).w,d0
		addi.w	#$100,d0
		move.w	d0,$34(a0)
		move.w	#-$800,x_vel(a0)
		move.w	#-$3C0,y_vel(a0)
		move.b	#4,$40(a0)
		move.l	#RobotnikDrawings,$42(a0)
		move.b	#1,$3E(a0)
		bsr.w	DCRSDK_EscapePlace
		jsr	(Perform_Art_Scaling).l
		jmp	(Draw_Sprite).l
; ---------------------------------------------------------------------------

.fly:
		subq.w	#1,$1C(a0)
		bpl.s	.samedrawing
		moveq	#0,d0
		move.b	anim_frame(a0),d0
		addq.b	#1,d0
		cmpi.b	#6,d0
		bhi.w	.left
		move.b	d0,anim_frame(a0)
		cmpi.b	#2,d0				; the first is done with: the last goes there
		bne.s	.unpacked
		lea	(ArtKos_RobotnikEscape3).l,a1
		lea	(RobotnikDrawing5).l,a2
		jsr	(Queue_Kos).l
		moveq	#2,d0

.unpacked:
		add.w	d0,d0
		move.w	.times(pc,d0.w),$1C(a0)
		add.w	d0,d0
		move.l	.drawings(pc,d0.w),$42(a0)

.samedrawing:
		subq.b	#1,$25(a0)
		bpl.s	.samesize
		move.b	#4,$25(a0)
		move.b	$40(a0),d0
		addq.b	#1,d0
		bmi.s	.samesize
		move.b	d0,$40(a0)
		jsr	(Perform_Art_Scaling).l

.samesize:
		move.w	x_vel(a0),d0
		addi.w	#$28,d0
		cmpi.w	#$80,d0
		bgt.s	.fullspeed
		move.w	d0,x_vel(a0)

.fullspeed:
		move.w	y_vel(a0),d0
		addq.w	#8,d0
		cmpi.w	#$40,d0
		bge.s	.level
		move.w	d0,y_vel(a0)

.level:
		bsr.s	DCRSDK_EscapePlace
		jmp	(Draw_Sprite).l
; ---------------------------------------------------------------------------

.times:
		dc.w $20, $20, $10, 8, 8, 8, $200
.drawings:
		dc.l RobotnikDrawings, RobotnikDrawings
		dc.l RobotnikDrawings+LBZ_DRAWING, RobotnikDrawings+(LBZ_DRAWING*2), RobotnikDrawings+(LBZ_DRAWING*3)
		dc.l RobotnikDrawing4, RobotnikDrawing5
; ---------------------------------------------------------------------------

.left:
		move.l	#.gone,(a0)
		move.w	#60,$1C(a0)
		rts
; ---------------------------------------------------------------------------
; A second on, the platform drops

.gone:
		subq.w	#1,$1C(a0)
		bne.s	.wait
		bset	#1,(_unkFA88).w
		jmp	(Delete_Current_Sprite).l

.wait:
		rts

; =============== S U B R O U T I N E =======================================
; Moved, and drawn from the middle whatever his size

DCRSDK_EscapePlace:
		move.w	x_vel(a0),d0
		ext.l	d0
		lsl.l	#8,d0
		add.l	d0,$30(a0)
		move.w	y_vel(a0),d0
		ext.l	d0
		lsl.l	#8,d0
		add.l	d0,$34(a0)
		moveq	#0,d0
		move.b	$40(a0),d0
		addq.w	#4,d0
		move.l	#$100,d1
		divu.w	d0,d1
		move.w	$30(a0),d0
		add.w	d1,d0
		move.w	d0,x_pos(a0)
		move.w	$34(a0),d0
		sub.w	d1,d0
		move.w	d0,y_pos(a0)
		rts
; End of function DCRSDK_EscapePlace

; ---------------------------------------------------------------------------
ObjDat_DCRSDKEscape:
		dc.l Map_ScaledArt
		dc.w make_art_tile(ArtTile_LBZFinalBoss2,0,0)
		dc.w $300
		dc.b $20, $20, 0, 0

; =============== S U B R O U T I N E =======================================
; At loc_72E36, before the Death Egg's parts are made: all of it further right

DCRSDK_LBZLaunchPlace:
		bsr.w	DCRSDK_IsLBZOrigins
		beq.s	.done
		move.w	(Camera_X_pos).w,d0
		addi.w	#LBZ_ENDING_VIEW,d0
		move.w	d0,x_pos(a0)
		move.w	(Camera_Y_pos).w,d0
		subq.w	#6,d0
		move.w	d0,y_pos(a0)

.done:
		rts
; End of function DCRSDK_LBZLaunchPlace

; =============== S U B R O U T I N E =======================================
; At loc_72EBC, a part that rises: slower, so that the bars stay round the Death Egg

DCRSDK_LBZRiseSpeed:
		bsr.w	DCRSDK_IsLBZOrigins
		beq.s	.done
		move.w	y_vel(a0),d1
		subi.w	#$40,d1
		muls.w	#11,d1
		divs.w	#8,d1
		addi.w	#$18,d1
		move.w	d1,y_vel(a0)

.done:
		rts
; End of function DCRSDK_LBZRiseSpeed

; =============== S U B R O U T I N E =======================================
; At Level, with DCRSDK_keep_music as above: Sonic & Knuckles' opening without Sonic, the
; banner or the menu. The Death Egg comes down on the volcano, small explosions all over it,
; and the view goes on down over the island. Start skips it.

DEATHEGG_FALL =		175			; frames down to the volcano
DEATHEGG_AFTER =	24			; the landing's sound is heard to its end in the dark
SMALL_TILE =		$500
SMALL_LIFE =		24			; frames a small explosion lasts
SMALL_EVERY =		8			; and between one and the next
SMALL_WIDEST =		50			; how far from the Death Egg's middle
SKTitle_BackgroundMap =	Chunk_table+$7CC0

DCRSDK_DeathEggFalls:
		clr.b	(DCRSDK_keep_music).w
		moveq	#signextendB(cmd_FadeOut),d0
		jsr	(Play_Music).l
		jsr	(Pal_FadeToBlack).l
		move	#$2700,sr
		move.w	(VDP_reg_1_command).w,d0
		andi.b	#$BF,d0
		move.w	d0,(VDP_control_port).l
		lea	(VDP_control_port).l,a6
		move.w	#$8004,(a6)
		move.w	#$8230,(a6)
		move.w	#$8407,(a6)
		move.w	#$9001,(a6)
		move.w	#$9200,(a6)
		move.w	#$8B03,(a6)
		move.w	#$8700,(a6)
		move.w	#$8C81,(a6)
		clr.b	(Water_full_screen_flag).w
		clr.b	(Water_flag).w
		clr.b	(Level_started_flag).w
		clr.w	(Kos_decomp_queue_count).w
		clearRAM Kos_decomp_stored_registers,(Kos_decomp_module_end-Kos_decomp_stored_registers)
		jsr	(Clear_Nem_Queue).l
		jsr	(Clear_DisplayData).l
		clearRAM Sprite_table_input,$400
		clearRAM Object_RAM,(Object_RAM_end-Object_RAM)
		jsr	(Init_SpriteTable).l
		move	#$2300,sr
		clr.l	(Camera_X_pos).w
		clr.l	(Camera_Y_pos).w
		clr.l	(Camera_X_pos_P2).w
		clr.l	(Camera_Y_pos_P2).w
		clr.w	(Camera_X_pos_P2_copy).w
		clr.w	(Camera_Y_pos_P2_copy).w
		clr.w	(Events_bg).w
		clr.w	(Events_routine_fg).w
		clr.w	(Screen_shake_flag).w

		lea	.art(pc),a3
		moveq	#4-1,d7

.load:
		movea.l	(a3)+,a0
		movea.l	(a3)+,a1
		move.l	a1,d1
		andi.l	#$FFFFFF,d1
		movem.l	d1/d7/a3,-(sp)
		jsr	(Kos_Decomp).l
		movem.l	(sp)+,d1/d7/a3
		move.w	(a3)+,d2
		move.w	(a3)+,d3
		jsr	(Add_To_DMA_Queue).l
		dbf	d7,.load
		move.b	#VInt_ID_12,(V_int_routine).w
		jsr	(Wait_VSync).l
		lea	(SKTitle_BackgroundMap).l,a1
		lea	(MapEni_SKTitle_Background).l,a0
		moveq	#0,d0
		jsr	(Eni_Decomp).l
		lea	(SKTitle_BackgroundMap).l,a1
		move.l	#vdpComm(VRAM_Plane_B_Name_Table,VRAM,WRITE),d0
		move	#$2700,sr			; V-int would move the VDP's address halfway through a row
		jsr	(RAM_Map_Data_To_VDP).l
		move	#$2300,sr

		lea	(Pal_SKTitle_Sonic).l,a0
		lea	(Target_palette).w,a1
		moveq	#bytesToLcnt($80),d0

.palette:
		move.l	(a0)+,(a1)+
		dbf	d0,.palette
		lea	(Pal_LBZEnding).l,a0		; the explosions' colours, in a line nothing else here uses
		lea	(Target_palette_line_2).w,a1
		moveq	#bytesToLcnt($20),d0

.explosions:
		move.l	(a0)+,(a1)+
		dbf	d0,.explosions
		move.w	#$0AE,(Target_palette_line_2+(7*2)).w	; their ring, as Origins has it
		move.l	#Obj_SKTitle_DeathEgg,(Player_2).w
		move.l	#Obj_SKTitle_Mountain,(Reserved_object_3).w
		move.w	(VDP_reg_1_command).w,d0
		ori.b	#$40,d0
		move.w	d0,(VDP_control_port).l
		move.w	#$40-1,(Palette_fade_info).w
		jsr	(Pal_FillBlack).l
		move.w	#((Sound_DeathEggNote-SndBank)&$7FFF)|$8000,d1	; it has the charge's number while this plays
		bsr.w	.setnote

		moveq	#0,d5				; the frame
		moveq	#0,d6				; frames the view has been still

.frame:
		movem.l	d5-d6,-(sp)
		move.b	#VInt_ID_1A,(V_int_routine).w
		jsr	(Wait_VSync).l
		movem.l	(sp),d5-d6
		tst.w	d5				; with the picture, and as long as the way down
		bne.s	.nosound
		moveq	#signextendB(sfx_CDCharge),d0
		jsr	(Play_SFX).l

.nosound:
		cmpi.w	#22,d5
		bhs.s	.faded
		jsr	(Pal_FromBlack).l
		movem.l	(sp),d5-d6

.faded:
		moveq	#SMALL_EVERY-1,d0
		and.w	d5,d0
		bne.s	.nosmall
		bsr.w	DCRSDK_MakeSmall

.nosmall:
		jsr	(Process_Sprites).l
		jsr	(Render_Sprites).l
		movem.l	(sp),d5-d6
		tst.w	d5
		bne.s	.notfirst
		move.l	#($F0-(DEATHEGG_FALL/2))<<16,(Player_2+y_pos).w	; from higher up than the title's

.notfirst:
		cmpi.w	#DEATHEGG_FALL-128,d5		; the view follows for the last part
		bhs.s	.follows
		clr.w	(Camera_Y_pos_P2).w

.follows:
		cmpi.w	#1,(Events_routine_fg).w	; it has landed, or the shaking after that is over
		bne.s	.notlanded
		tst.w	(Screen_shake_flag).w
		beq.s	.notlanded
		move.l	#PCM_LandingSteps,d1		; recorded: it is none of the game's sounds
		move.w	#LANDING_BLOCKS,d2
		moveq	#1,d3
		jsr	(DCRSDK_LoadSound).l
		st	4(sp)				; d6's top byte: the sound driver is gone
		moveq	#30,d0				; the sound chip is reset with the Z80, and that takes a while

.reset:
		dbf	d0,.reset
		move.w	#$100,(Z80_reset).l

.notlanded:
		clr.w	(Events_routine_fg).w		; (1 is Sonic's streaks on the other plane)
		jsr	(SKTitle_DeformBG).l
		movem.l	(sp)+,d5-d6
		cmpi.w	#$100,(Camera_Y_pos_P2).w
		bne.s	.moving
		addq.w	#1,d6

.moving:
		cmpi.w	#30,d5
		bls.s	.noskip
		move.b	(Ctrl_1_pressed).w,d0
		or.b	(Ctrl_2_pressed).w,d0
		bmi.s	.over				; Start

.noskip:
		addq.w	#1,d5
		cmpi.w	#30,d6
		blo.w	.frame

.over:
		move.l	d6,-(sp)
		jsr	(Pal_FadeToBlack).l
		move.w	#((Sound_CDCharge-SndBank)&$7FFF)|$8000,d1
		move.l	(sp)+,d6
		bpl.s	.setnote
		cmpi.w	#30,d6				; Start ended it: not then
		blo.s	.quiet
		moveq	#DEATHEGG_AFTER-1,d5

.after:
		move.b	#VInt_ID_12,(V_int_routine).w
		jsr	(Wait_VSync).l
		dbf	d5,.after

.quiet:
		stopZ80					; to silence, without a click
		st	(Z80_RAM+zSplashStop).l
		startZ80
		move.b	#VInt_ID_12,(V_int_routine).w
		jsr	(Wait_VSync).l
		move	sr,-(sp)
		move	#$2700,sr
		stopZ80					; the driver's own start does not wait for it
		jsr	(SndDrvInit).l
		move	(sp)+,sr
		rts

.setnote:
		move	sr,-(sp)
		move	#$2700,sr
		stopZ80
		lea	(Z80_RAM+z80_SFXPointers+((sfx_CDCharge-sfx__First)*2)).l,a0
		move.b	d1,(a0)+			; low byte first
		lsr.w	#8,d1
		move.b	d1,(a0)
		startZ80
		move	(sp)+,sr
		rts
; ---------------------------------------------------------------------------

.art:
		dc.l ArtKos_SKTitleScreenBG, RAM_start
		dc.w tiles_to_bytes($000), $E20
		dc.l ArtKos_SKTitle_DeathEgg, RAM_start+$4E00
		dc.w tiles_to_bytes(ArtTile_SKTitle_DeathEgg), $720
		dc.l ArtKos_SKTitle_Mountain, RAM_start+$5D00
		dc.w tiles_to_bytes(ArtTile_SKTitle_Mountain), $150
		dc.l ArtKos_SmallExplosion, RAM_start+$6000
		dc.w tiles_to_bytes(SMALL_TILE), 5*128/2
; End of function DCRSDK_DeathEggFalls

; =============== S U B R O U T I N E =======================================
; A small explosion somewhere on the Death Egg: a ball, then its smoke breaking up

DCRSDK_MakeSmall:
		jsr	(AllocateObject).l
		bne.s	.done
		jsr	(Random_Number).l
		move.w	d0,d1
		swap	d0
		andi.w	#$7F,d1
		andi.w	#$7F,d0
		subi.w	#64,d1				; d1 = across, d0 = down
		subi.w	#64,d0

.inside:
		move.w	d1,d2
		muls.w	d2,d2
		move.w	d0,d3
		muls.w	d3,d3
		add.l	d3,d2
		cmpi.l	#SMALL_WIDEST*SMALL_WIDEST,d2
		bls.s	.place
		muls.w	#3,d1
		divs.w	#4,d1
		muls.w	#3,d0
		divs.w	#4,d0
		bra.s	.inside
; ---------------------------------------------------------------------------

.place:
		add.w	(Player_2+x_pos).w,d1
		add.w	(Player_2+y_pos).w,d0
		move.w	d1,x_pos(a1)
		move.w	d0,y_pos(a1)
		move.w	#$8000,y_pos+2(a1)		; it has its first step to come
		move.l	#Map_SmallExplosion,mappings(a1)
		move.w	#make_art_tile(SMALL_TILE,1,0),art_tile(a1)
		move.b	#8,width_pixels(a1)
		move.b	#8,height_pixels(a1)
		move.l	#Obj_DCRSDKSmall,(a1)

.done:
		rts
; End of function DCRSDK_MakeSmall

; ---------------------------------------------------------------------------
; anim_frame = its age. Priority 0: in front of the rest

Obj_DCRSDKSmall:
		subi.l	#$8000,y_pos(a0)
		moveq	#0,d0
		move.b	anim_frame(a0),d0
		cmpi.b	#SMALL_LIFE,d0
		bhs.s	.over
		addq.b	#1,anim_frame(a0)
		move.b	.pictures(pc,d0.w),mapping_frame(a0)
		jmp	(Draw_Sprite).l
; ---------------------------------------------------------------------------

.over:
		jmp	(Delete_Current_Sprite).l
; ---------------------------------------------------------------------------
.pictures:
		dc.b 0, 0, 0, 1, 1, 1, 2, 2, 2, 2, 2
		dc.b 3, 3, 3, 3, 3, 3, 4, 4, 4, 4, 4, 4, 4

Map_SmallExplosion:
		dc.w .ball-Map_SmallExplosion
		dc.w .ring-Map_SmallExplosion
		dc.w .smoke-Map_SmallExplosion
		dc.w .thin-Map_SmallExplosion
		dc.w .last-Map_SmallExplosion
.ball:		dc.w 1
		dc.b -6, 5, 0, 0, $FF, -5
.ring:		dc.w 1
		dc.b -7, 5, 0, 4, $FF, -6
.smoke:		dc.w 1
		dc.b -8, 5, 0, 8, $FF, -6
.thin:		dc.w 1
		dc.b -8, 5, 0, 12, $FF, -5
.last:		dc.w 1
		dc.b -8, 5, 0, 16, $FF, -6

ArtKos_SmallExplosion:
		binclude "DCRSDK/Small Explosion.kos"
		even
ArtKos_RobotnikEscape1:
		binclude "DCRSDK/Robotnik Escape 1.kos"
		even
ArtKos_RobotnikEscape2:
		binclude "DCRSDK/Robotnik Escape 2.kos"
		even
ArtKos_RobotnikEscape3:
		binclude "DCRSDK/Robotnik Escape 3.kos"
		even
