; ===========================================================================
; DCRSDK Edition: TITLE SCREEN's S3 1103 choice
;
; 68000 version of src/dcrsdk_title_1103.c: the title of the Sonic 3 prototype of 3
; November 1993, with its own SEGA screen before it. Sonic runs across at twice his size
; and the logo turns blue behind him. The title is one still picture, and the banner rises
; over it and settles. PRESS START, the menu, the credits and the demos are the ones the
; S3&K title has. 'DCRSDK/tools/build_title_1103_md.py' makes the art.
; ===========================================================================

TITLE_S3_1103 =		4			; an OPT_TITLE_SCREEN value

T1103_SONIC_TILE =	$88			; SEGA screen: Sonic, doubled
T1103_POSE_TILES =	$58
T1103_STREAKS =		35			; the streaks: every second line from here
T1103_STREAK_LINE =	78
T1103_RUN_STEP =	$20
T1103_RUN_FRAMES =	12
T1103_LIGHT_FRAMES =	7*4

T1103_TEXT_TILE =	$200			; title: the menu's and the credits' letters
T1103_BANNER_TILE =	$400
T1103_banner =		Player_1		; an object's slot, though none is there
t1103_place =		$30			; its variables: long, 16.16
t1103_side =		$34
t1103_falling =		$35			; and byte: not there yet

; ---------------------------------------------------------------------------
; From Title_Screen, once it has cleared everything. Interrupts are off.

DCRSDK_Title1103:
		bsr.w	T1103_SegaScreen
		jsr	(Pal_FadeToBlack).l
		lea	T1103_TitleRegisters(pc),a0
		bsr.w	T1103_Begin
		bsr.w	T1103_ClearPlaneA		; all 64 rows: the banner drops below its place
		clearRAM	Sprite_table_input,(Sprite_table_input_end-Sprite_table_input)
		clearRAM	Object_RAM,(Kos_decomp_buffer-Object_RAM)

		lea	(ArtKos_1103Banner).l,a0
		lea	(RAM_start).l,a1
		move.w	#tiles_to_bytes(T1103_BANNER_TILE),d2
		bsr.w	T1103_KosToVRAM
		lea	(ArtKos_1103Sonic).l,a0
		lea	(RAM_start+$2000).l,a1
		moveq	#0,d2
		bsr.w	T1103_KosToVRAM
		lea	(MapEni_1103Banner).l,a0
		move.w	#make_art_tile(T1103_BANNER_TILE,3,0),d0
		move.l	#vdpComm(VRAM_Plane_A_Name_Table,VRAM,WRITE),d3
		bsr.w	T1103_MapToPlane
		jsr	(Plane_Map_To_VRAM).l
		lea	(MapEni_1103Sonic).l,a0
		move.w	#make_art_tile(0,2,0),d0
		move.l	#vdpComm(VRAM_Plane_B_Name_Table,VRAM,WRITE),d3
		bsr.w	T1103_MapToPlane
		jsr	(Plane_Map_To_VRAM).l
		move.l	#vdpComm(tiles_to_bytes(T1103_TEXT_TILE),VRAM,WRITE),(VDP_control_port).l
		lea	(ArtNem_TitleScreenText).l,a0
		jsr	(Nem_Decomp).l
		move.l	#vdpComm(tiles_to_bytes(T1103_TEXT_TILE+ArtTile_Title_Options-ArtTile_Title_Menu),VRAM,WRITE),(VDP_control_port).l
		jsr	(DCRSDK_LoadTitleOptions).l
		jsr	(DCRSDK_TitleUnlocks).l

		jsr	(DCRSDK_Label1103).l
		move.l	#Obj_TitleCopyright,(Dynamic_object_RAM).w
		move.l	#Obj_DCRSDKTitleCredit,(Dynamic_object_RAM+object_size).w
		move.l	#Obj_DCRSDKTitleSelection,(Player_2).w	; from the start, as on the game's own title
		lea	(T1103_banner).w,a2
		st	t1103_falling(a2)
		bsr.w	T1103_Sprites
		lea	(T1103_banner).w,a2
		move.w	#$400,y_vel(a2)
		move.l	#-96<<16,t1103_place(a2)
		move.w	#-96,(V_scroll_value).w
		bsr.w	T1103_Load

		lea	(Pal_TitleSonicD+$40).l,a0	; the lines the picture leaves free have our title's own
		lea	(Normal_palette).w,a1
		moveq	#bytesToLcnt($40),d0

.textpalette:
		move.l	(a0)+,(a1)+
		dbf	d0,.textpalette
		lea	Pal_1103Title(pc),a0
		moveq	#bytesToLcnt($40),d0

.palette:
		move.l	(a0)+,(a1)+
		dbf	d0,.palette

		bsr.w	T1103_Frame
		bsr.w	T1103_DisplayOn
		move.w	#15*60,(Demo_timer).w
		btst	#6,(Graphics_flags).w
		beq.s	.ntsc
		move.w	#15*50,(Demo_timer).w

.ntsc:
		moveq	#signextendB(mus_TitleScreen),d0
		jsr	(Play_Music).l

.loop:
		move.b	#VInt_ID_1A,(V_int_routine).w
		jsr	(Wait_VSync).l
		tst.b	(T1103_banner+t1103_falling).w
		beq.s	.still
		bsr.s	T1103_BannerStep
		bne.s	.still
		bsr.s	T1103_Sprites
		bra.s	.loop
; ---------------------------------------------------------------------------

.still:
		bsr.s	T1103_Sprites
		tst.w	(Demo_timer).w
		beq.s	.demo
		move.b	(Ctrl_1_pressed).w,d0
		or.b	(Ctrl_2_pressed).w,d0
		andi.b	#button_start_mask,d0
		beq.s	.loop
		jmp	(loc_DCRSDK_TitleChosen).l
; ---------------------------------------------------------------------------

.demo:
		jmp	(loc_4278).l

; =============== S U B R O U T I N E =======================================
; The objects, whose letters are elsewhere in VRAM on this title

T1103_Sprites:
		jsr	(Process_Sprites).l
		move.w	#make_art_tile(T1103_TEXT_TILE,0,1),(Player_2+art_tile).w
		move.w	#make_art_tile(T1103_TEXT_TILE,1,1),(Dynamic_object_RAM+art_tile).w
		move.w	#make_art_tile(T1103_TEXT_TILE,1,1),(Dynamic_object_RAM+object_size+art_tile).w
		jsr	(Render_Sprites).l
		jmp	(DCRSDK_TitleBack).l
; End of function T1103_Sprites

; =============== S U B R O U T I N E =======================================
; TitleBanner_Raise: it falls towards its place faster and faster, and at each turn at
; half the speed. Z clear once it is there.

T1103_BannerStep:
		lea	(T1103_banner).w,a2
		move.b	t1103_side(a2),d2
		move.w	y_vel(a2),d0
		ext.l	d0
		lsl.l	#8,d0
		add.l	d0,t1103_place(a2)
		move.w	t1103_place(a2),d0
		move.w	d0,(V_scroll_value).w
		clr.b	t1103_side(a2)
		moveq	#$40,d1
		tst.w	d0
		bmi.s	.speed
		bne.s	.past
		cmpi.w	#-$5B,y_vel(a2)
		beq.s	.there

.past:
		st	t1103_side(a2)
		neg.w	d1

.speed:
		add.w	d1,y_vel(a2)
		cmp.b	t1103_side(a2),d2
		beq.s	.moving
		asr	y_vel(a2)

.moving:
		moveq	#0,d0
		rts
; ---------------------------------------------------------------------------

.there:
		clr.b	t1103_falling(a2)
		moveq	#1,d0
		rts
; End of function T1103_BannerStep

; =============== S U B R O U T I N E =======================================

T1103_SegaScreen:
		moveq	#signextendB(cmd_Stop),d0	; a menu's song may still be fading
		jsr	(Play_Music).l
		lea	T1103_SegaRegisters(pc),a0
		bsr.w	T1103_Begin
		move.l	#vdpComm(tiles_to_bytes(1),VRAM,WRITE),(VDP_control_port).l
		lea	(ArtNem_1103Sega).l,a0
		jsr	(Nem_Decomp).l
		move.l	#vdpComm(tiles_to_bytes($80),VRAM,WRITE),(VDP_control_port).l
		lea	(ArtNem_1103SegaStreaks).l,a0
		jsr	(Nem_Decomp).l
		bsr.w	T1103_DoubleSonic
		lea	(MapEni_1103Sega).l,a0
		moveq	#0,d0
		move.l	#vdpComm($A000,VRAM,WRITE),d3
		bsr.w	T1103_MapToPlane
		jsr	(Plane_Map_To_VRAM_2).l
		bsr.w	T1103_ClearPlaneA
		move.l	#vdpComm(VRAM_Plane_A_Name_Table+(9*$100)+(40*2),VRAM,WRITE),d0
		move.w	#$A080,d1			; the shades darken to the right
		moveq	#1,d2
		moveq	#0,d3				; lines moved the way they lag
		bsr.w	T1103_StreaksToPlane
		bsr.w	T1103_Load
		lea	Pal_1103Sega(pc),a0
		lea	(Normal_palette).w,a1
		moveq	#bytesToLcnt($80),d0

.palette:
		move.l	(a0)+,(a1)+
		dbf	d0,.palette
		bsr.w	T1103_Frame
		bsr.w	T1103_DisplayOn

		move.w	#$1E8,d4			; d4 = Sonic
		moveq	#-T1103_RUN_STEP,d5
		bsr.s	T1103_Pass

		move	#$2700,sr
		bsr.w	T1103_ClearPlaneA
		lea	(H_scroll_buffer).w,a1
		move.w	#bytesToLcnt(224*4),d0

.hscroll:
		clr.l	(a1)+
		dbf	d0,.hscroll
		move.l	#vdpComm(VRAM_Plane_A_Name_Table+(9*$100)+(80*2),VRAM,WRITE),d0
		move.w	#$A087,d1
		moveq	#-1,d2
		moveq	#4,d3
		bsr.w	T1103_StreaksToPlane
		move	#$2300,sr
		subi.w	#$28,d4
		moveq	#T1103_RUN_STEP,d5
		bsr.s	T1103_Pass

		moveq	#signextendB(cmd_SEGA),d0
		jsr	(Play_Music).l
		move.w	#3*60,(Demo_timer).w

.wait:
		move.b	#VInt_ID_14,(V_int_routine).w
		jsr	(Wait_VSync).l
		move.b	(Ctrl_1_pressed).w,d0
		or.b	(Ctrl_2_pressed).w,d0
		andi.b	#button_start_mask,d0
		bne.s	.over
		tst.w	(Demo_timer).w
		bne.s	.wait

.over:
		moveq	#signextendB(cmd_StopSEGA),d0
		jmp	(Play_Music).l
; End of function T1103_SegaScreen

; =============== S U B R O U T I N E =======================================
; One of the two passes: Sonic's 12 steps across, then the light through the logo, the
; streaks going on for 12 more. d4 = Sonic, d5 = his step, less than 0 to the left.

T1103_Pass:
		moveq	#0,d7

.run:
		add.w	d5,d4
		cmpi.w	#T1103_RUN_FRAMES-1,d7
		blo.s	.streaks
		tst.w	d5				; not on the last to the left
		bmi.s	.sonic

.streaks:
		bsr.s	T1103_MoveStreaks

.sonic:
		bsr.w	T1103_DrawSonic
		bsr.w	T1103_Frame
		addq.w	#1,d7
		cmpi.w	#T1103_RUN_FRAMES,d7
		blo.s	.run
		clr.l	(Sprite_table).w		; he has gone
		moveq	#0,d7

.light:
		cmpi.w	#T1103_RUN_FRAMES,d7
		bhs.s	.colours
		bsr.s	T1103_MoveStreaks

.colours:
		move.w	d7,d0
		andi.w	#3,d0
		bne.s	.same
		move.w	d7,d0
		add.w	d0,d0
		add.w	d0,d0				; a step is 8 colours, for 4 frames
		lea	T1103_RightLight(pc),a0
		lea	(Normal_palette).w,a1
		tst.w	d5
		bpl.s	.right
		lea	T1103_LeftLight(pc),a0
		lea	$10(a1),a1

.right:
		adda.w	d0,a0
		moveq	#4-1,d0

.colour:
		move.l	(a0)+,(a1)+
		dbf	d0,.colour

.same:
		bsr.w	T1103_Frame
		addq.w	#1,d7
		cmpi.w	#T1103_LIGHT_FRAMES,d7
		blo.s	.light
		rts
; End of function T1103_Pass

; =============== S U B R O U T I N E =======================================

T1103_MoveStreaks:
		lea	(H_scroll_buffer+(T1103_STREAK_LINE*4)).w,a1
		tst.w	d5
		bmi.s	.left
		addq.w	#4,a1				; the lines between

.left:
		moveq	#T1103_STREAKS-1,d0

.streak:
		add.w	d5,(a1)
		addq.w	#8,a1
		dbf	d0,.streak
		rts
; End of function T1103_MoveStreaks

; ---------------------------------------------------------------------------
; The logo's colours as the light passes
T1103_LeftLight:
		dc.w $E60, $E60, $E60, $E60, $E60, $E60, $E60, $EEE
		dc.w $E62, $EEE, $EEE, $EEE, $EEE, $EEE, $EEE, $EEE
		dc.w $E84, $E62, $E60, $E60, $E60, $E60, $E60, $EEE
		dc.w $EA6, $E84, $E62, $E60, $E60, $E60, $E60, $EEE
		dc.w $EC8, $EA6, $E84, $E62, $E60, $E60, $E60, $EEE
		dc.w $EEC, $EC8, $EA6, $E84, $E62, $E60, $E60, $EEE
		dc.w $EEE, $EEC, $EC8, $EA6, $E84, $E62, $E60, $EEE
T1103_RightLight:
		dc.w $EEE, $E60, $E60, $E60, $E60, $E60, $E60, $E60
		dc.w $EEE, $E62, $E60, $E60, $E60, $E60, $E60, $E60
		dc.w $EEE, $E84, $E62, $E60, $E60, $E60, $E60, $E60
		dc.w $EEE, $EA6, $E84, $E62, $E60, $E60, $E60, $E60
		dc.w $EEE, $EC8, $EA6, $E84, $E62, $E60, $E60, $E60
		dc.w $EEE, $EEC, $EC8, $EA6, $E84, $E62, $E60, $E60
		dc.w $EEE, $EEE, $EEC, $EC8, $EA6, $E84, $E62, $E60

; =============== S U B R O U T I N E =======================================
; The streaks on plane A, ten rows of them: eight shades, the solid one going on for 41
; tiles more. d0 = VDP command for the first, d1 = the first tile, d2 = to the next. Then
; each line starts behind Sonic by its own distance: d3 = 0 for the lines of the pass to
; the left, 4 for those between.

T1103_StreaksToPlane:
		lea	(VDP_data_port).l,a6
		moveq	#10-1,d6

.row:
		move.l	d0,VDP_control_port-VDP_data_port(a6)
		move.w	d1,-(sp)
		moveq	#8-1,d7

.shade:
		moveq	#0,d5
		cmpi.w	#$A087,d1
		bne.s	.tile
		moveq	#41,d5

.tile:
		move.w	d1,(a6)
		dbf	d5,.tile
		add.w	d2,d1
		dbf	d7,.shade
		move.w	(sp)+,d1
		addi.l	#$100<<16,d0
		dbf	d6,.row

		lea	(H_scroll_buffer+(T1103_STREAK_LINE*4)).w,a1
		adda.w	d3,a1
		lea	T1103_StreakStart(pc),a0
		moveq	#T1103_STREAKS-1,d6

.line:
		moveq	#0,d0
		move.b	(a0)+,d0
		tst.w	d3
		beq.s	.place
		neg.w	d0

.place:
		move.w	d0,(a1)
		addq.w	#8,a1
		dbf	d6,.line
		rts
; End of function T1103_StreaksToPlane

; ---------------------------------------------------------------------------
T1103_StreakStart:
		dc.b $12, 4, 4, 2, 2, 2, 2, 0, 0, 0, 0, 0, 0, 0, 0, 4, 4, 6
		dc.b 10, 8, 6, 4, 4, 4, 4, 6, 6, 8, 8, 10, 10, 12, 14, 16, $16
		even

; =============== S U B R O U T I N E =======================================
; Sonic's six sprites. d4 = where he is, d5 = his step, d7 = frames so far

T1103_DrawSonic:
		lea	T1103_SonicPieces(pc),a0
		lea	(Sprite_table).w,a1
		moveq	#3,d3
		and.w	d7,d3
		mulu.w	#T1103_POSE_TILES,d3
		addi.w	#make_art_tile(T1103_SONIC_TILE,2,1),d3
		tst.w	d5
		bpl.s	.right
		ori.w	#$800,d3

.right:
		moveq	#1,d6				; link

.piece:
		move.w	(a0)+,d0			; d0 = y
		move.w	(a0)+,d1			; d1 = x
		move.w	(a0)+,d2			; d2 = size
		tst.w	d5
		bpl.s	.facing
		neg.w	d1
		subi.w	#32,d1
		cmpi.w	#7,d2
		bne.s	.facing
		addi.w	#16,d1				; the narrow one

.facing:
		add.w	d4,d1
		ble.s	.off
		cmpi.w	#$200,d1
		blo.s	.on

.off:
		moveq	#0,d0
		moveq	#1,d1

.on:
		move.w	d0,(a1)+
		move.b	d2,(a1)+
		move.b	d6,(a1)+
		move.w	(a0)+,d0
		add.w	d3,d0
		move.w	d0,(a1)+
		move.w	d1,(a1)+
		addq.w	#1,d6
		cmpi.w	#6,d6
		bls.s	.piece
		clr.b	-5(a1)				; the last one
		rts
; End of function T1103_DrawSonic

; ---------------------------------------------------------------------------
T1103_SonicPieces:	; y, x, size, tile
		dc.w $F0-40, -16, $F, 0
		dc.w $F0-40, 16, 7, $10
		dc.w $F0-8, -32, $F, $18
		dc.w $F0+24, -32, $F, $28
		dc.w $F0-8, 0, $F, $38
		dc.w $F0+24, 0, $F, $48

; =============== S U B R O U T I N E =======================================
; Sonic's four poses at twice their size, to VRAM

T1103_DoubleSonic:
		lea	(ArtKos_1103SegaSonic).l,a0
		lea	(RAM_start+$4000).l,a1
		jsr	(Kos_Decomp).l
		lea	(RAM_start+$4000).l,a0
		lea	(RAM_start).l,a1
		moveq	#0,d3
		moveq	#4*11-1,d7			; two tiles, one above the other, each time

.two:
		moveq	#2-1,d6				; their left half, then their right

.half:
		movea.l	a0,a2
		moveq	#16-1,d5

.line:
		move.w	(a2),d0
		addq.w	#4,a2
		moveq	#4-1,d4

.pixel:
		lsl.l	#8,d1
		rol.w	#4,d0
		moveq	#$F,d2
		and.w	d0,d2
		move.b	.doubled(pc,d2.w),d1
		dbf	d4,.pixel
		move.l	d1,(a1)+
		move.l	d1,(a1)+
		dbf	d5,.line
		addq.w	#2,a0
		dbf	d6,.half
		lea	$40-4(a0),a0
		dbf	d7,.two
		move.l	#RAM_start&$FFFFFF,d1
		move.w	#tiles_to_bytes(T1103_SONIC_TILE),d2
		move.w	#tiles_to_bytes(4*T1103_POSE_TILES)/2,d3
		jmp	(Add_To_DMA_Queue).l
; End of function T1103_DoubleSonic

; ---------------------------------------------------------------------------
.doubled:	dc.b $00, $11, $22, $33, $44, $55, $66, $77, $88, $99, $AA, $BB, $CC, $DD, $EE, $FF

; =============== S U B R O U T I N E =======================================
; The display off, everything cleared and the registers at a0. Interrupts are off after.

T1103_Begin:
		move	#$2700,sr
		move.w	(VDP_reg_1_command).w,d0
		andi.b	#$BF,d0
		move.w	d0,(VDP_control_port).l
		move.l	a0,-(sp)
		jsr	(Clear_DisplayData).l
		movea.l	(sp)+,a0

.register:
		move.w	(a0)+,d0
		beq.s	.set
		move.w	d0,(VDP_control_port).l
		bra.s	.register

.set:
		lea	(Normal_palette).w,a1
		moveq	#bytesToLcnt($80),d0

.palette:
		clr.l	(a1)+
		dbf	d0,.palette
		clr.w	(DMA_queue).w
		move.l	#DMA_queue,(DMA_queue_slot).w
		jmp	(Init_SpriteTable).l
; End of function T1103_Begin

; ---------------------------------------------------------------------------
T1103_SegaRegisters:
		dc.w $8004, $8230, $8405, $9003, $9200, $8B03, $8700, $8C81, 0	; plane B at $A000. Both 128x32
T1103_TitleRegisters:
		dc.w $8004, $8230, $8407, $9011, $9200, $8B03, $8720, $8C81, 0	; 64x64

; =============== S U B R O U T I N E =======================================

T1103_DisplayOn:
		move.w	(VDP_reg_1_command).w,d0
		ori.b	#$40,d0
		move.w	d0,(VDP_control_port).l
		rts
; End of function T1103_DisplayOn

; =============== S U B R O U T I N E =======================================

T1103_Frame:
		move.b	#VInt_ID_2,(V_int_routine).w
		jmp	(Wait_VSync).l
; End of function T1103_Frame

; =============== S U B R O U T I N E =======================================
; Sends the art that is waiting while all is black, before the colours. It is more than fits
; between two frames, and so is what came before it: the second is for the frame that missed,
; or the picture would first show from part way down

T1103_Load:
		bsr.s	T1103_Frame
		bra.s	T1103_Frame
; End of function T1103_Load

; =============== S U B R O U T I N E =======================================

T1103_ClearPlaneA:
		move.l	#vdpComm(VRAM_Plane_A_Name_Table,VRAM,WRITE),(VDP_control_port).l
		lea	(VDP_data_port).l,a6
		moveq	#0,d0
		move.w	#bytesToLcnt($2000),d1

.clear:
		move.l	d0,(a6)
		dbf	d1,.clear
		rts
; End of function T1103_ClearPlaneA

; =============== S U B R O U T I N E =======================================
; a0 = art, a1 = where in RAM to unpack it, d2 = its place in VRAM

T1103_KosToVRAM:
		move.l	a1,-(sp)
		move.w	d2,-(sp)
		jsr	(Kos_Decomp).l
		move.w	(sp)+,d2
		move.l	(sp)+,d1
		move.l	a1,d3
		sub.l	d1,d3
		lsr.w	#1,d3
		andi.l	#$FFFFFF,d1
		jmp	(Add_To_DMA_Queue).l
; End of function T1103_KosToVRAM

; =============== S U B R O U T I N E =======================================
; Unpacks a screen's map, a0, for Plane_Map_To_VRAM. d0 = its first tile, d3 = VDP command

T1103_MapToPlane:
		lea	(RAM_start+$6000).l,a1
		jsr	(Eni_Decomp).l
		move.l	d3,d0
		moveq	#40-1,d1
		moveq	#28-1,d2
		rts
; End of function T1103_MapToPlane

; ---------------------------------------------------------------------------
Pal_1103Sega:
		binclude "DCRSDK/Title 1103/Sega.pal"
Pal_1103Title:
		binclude "DCRSDK/Title 1103/Sonic.pal"
		binclude "DCRSDK/Title 1103/Banner.pal"
ArtNem_1103Sega:
		binclude "DCRSDK/Title 1103/Sega.nem"
		even
ArtNem_1103SegaStreaks:
		binclude "DCRSDK/Title 1103/Sega Streaks.nem"
		even
ArtKos_1103SegaSonic:
		binclude "DCRSDK/Title 1103/Sega Sonic.kos"
		even
MapEni_1103Sega:
		binclude "DCRSDK/Title 1103/Sega.eni"
		even
ArtKos_1103Banner:
		binclude "DCRSDK/Title 1103/Banner.kos"
		even
MapEni_1103Banner:
		binclude "DCRSDK/Title 1103/Banner.eni"
		even
ArtKos_1103Sonic:
		binclude "DCRSDK/Title 1103/Sonic.kos"
		even
MapEni_1103Sonic:
		binclude "DCRSDK/Title 1103/Sonic.eni"
		even
