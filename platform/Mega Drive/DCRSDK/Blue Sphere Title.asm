; ===========================================================================
; DCRSDK Edition: TITLE SCREEN's BLUE SPHERE choice
;
; 68000 version of src/dcrsdk_bs_title.c. Sonic & Knuckles' SEGA screen on a black page,
; fading as Blue Sphere 32Y does, then Blue Sphere's title coming up behind the logo with
; the music. 72 frames later the logo goes and PRESS START flashes between the bumpers.
; Then the menu opens as Blue Sphere's own does, the screen scrolling up into place. Start
; skips to that. Left alone until the song has
; played twice, it goes to the demo the way it would into a special stage.
;
; The title is the original's, BlueSpheresTitle, as it is with Sonic 1 locked on. This
; screen has its own copies of the objects that ask about that, as the variables for it
; are Blue Sphere's own. The menu is in its letters (P, N and a thicker 1, which it lacks,
; are drawn to match), with its two bumpers by the chosen line, whose stars take the
; colours of Sonic, Knuckles, Tails and Robotnik.
; ===========================================================================

TITLE_BLUE_SPHERE =	3			; an OPT_TITLE_SCREEN value

BSMENU_ART_TILE =	$680			; the credit's 8 tiles, then P, N and 1
BSMENU_TOP =		128+168			; the first line. The other is 16 lower
BSMENU_LOGO_ROWS =	11			; of plane B that the SEGA logo is on, from the 9th
BSMENU_LOGO_PLACE =	VRAM_Plane_B_Name_Table+(9*$80)
BSMENU_OPENS =		72			; frames after the music starts
BSMENU_DEMO =		$4F7			; the song twice through
BSMENU_DEMO_PAL =	$424
BSMENU_PRESS =		2			; its page while PRESS START is up
BSMENU_WHITE =		118			; about what a special stage takes to load

BSMenu =		Dynamic_object_RAM+(object_size*4)	; the object that chooses. Its page and line are at
						; skmenu_page and skmenu_line, as on the S&K title

; =============== S U B R O U T I N E =======================================
; Z set if the title is Blue Sphere's in this game. Keeps every register.

DCRSDK_IsBSTitle:
		cmpi.b	#TITLE_BLUE_SPHERE,(DCRSDK_options+OPT_TITLE_SCREEN).w
		bne.s	.done
		tst.w	(SK_alone_flag).w

.done:
		rts
; End of function DCRSDK_IsBSTitle

; =============== S U B R O U T I N E =======================================
; The SEGA screen fades in: in place of Pal_FadeFromBlack, and as long. Start skips it.

DCRSDK_BSSegaFade:
		clr.b	(DCRSDK_title_skip).w
		lea	(Target_palette).w,a1	; a black page. Line 2 is the logo's
		moveq	#bytesToLcnt($20),d0

.black:
		clr.l	(a1)+
		clr.l	(Target_palette_line_3-Target_palette)-4(a1)
		clr.l	(Target_palette_line_4-Target_palette)-4(a1)
		dbf	d0,.black
		lea	(Normal_palette).w,a1
		moveq	#bytesToLcnt($80),d0

.clear:
		clr.l	(a1)+
		dbf	d0,.clear
		clr.w	(Palette_fade_timer).w
		moveq	#22-1,d4

.frame:
		move.w	d4,-(sp)
		move.b	#VInt_ID_12,(V_int_routine).w
		jsr	(Wait_VSync).l
		btst	#button_start,(Ctrl_1_pressed).w
		bne.s	.skip
		bsr.s	DCRSDK_BSFadeStep
		move.w	(sp)+,d4
		dbf	d4,.frame
		rts
; ---------------------------------------------------------------------------

.skip:
		addq.w	#2,sp
		st	(DCRSDK_title_skip).w
		clr.w	(Demo_timer).w
		rts
; End of function DCRSDK_BSSegaFade

; =============== S U B R O U T I N E =======================================
; Every third frame, brings each of a colour's red, green and blue a level nearer to the
; target palette.

DCRSDK_BSFadeStep:
		subq.w	#1,(Palette_fade_timer).w
		bpl.s	.done
		move.w	#3-1,(Palette_fade_timer).w
		lea	(Normal_palette).w,a1
		lea	(Target_palette).w,a2
		moveq	#$40-1,d5

.colour:
		move.w	(a1),d0
		move.w	(a2)+,d1
		moveq	#$E,d2				; red, then green, then blue
		moveq	#2,d3

.component:
		move.w	d0,d4
		and.w	d2,d4
		move.w	d1,d6
		and.w	d2,d6
		cmp.w	d6,d4
		beq.s	.there
		blo.s	.brighter
		sub.w	d3,d0
		bra.s	.there

.brighter:
		add.w	d3,d0

.there:
		lsl.w	#4,d3
		lsl.w	#4,d2
		cmpi.w	#$E000,d2
		bne.s	.component
		move.w	d0,(a1)+
		dbf	d5,.colour

.done:
		rts
; End of function DCRSDK_BSFadeStep

; ---------------------------------------------------------------------------
; From SK_Alone_Title_Screen as it stops the SEGA voice. The logo, on plane A, stays
; while the title's art loads.

DCRSDK_BSTitle:
		btst	#button_start,(Ctrl_1_pressed).w
		beq.s	.noskip
		st	(DCRSDK_title_skip).w

.noskip:
		move	#$2700,sr
		clr.w	(Kos_decomp_queue_count).w
		clearRAM	Kos_decomp_stored_registers,(Kos_decomp_module_end-Kos_decomp_stored_registers)
		jsr	(Clear_Nem_Queue).l
		move.l	#vdpComm(tiles_to_bytes(ArtTile_BlueSphere_TitleText),VRAM,WRITE),(VDP_control_port).l
		lea	(ArtNem_CreditsText).l,a0
		jsr	(Nem_Decomp).l
		move.l	#vdpComm(tiles_to_bytes(ArtTile_BlueSphere_BG),VRAM,WRITE),(VDP_control_port).l
		lea	(ArtNem_BlueSphereSKLogo).l,a0
		jsr	(Nem_Decomp).l
		lea	(RAM_start).l,a1
		lea	(ArtKos_BlueSphereChar).l,a0
		jsr	(Kos_Decomp).l
		lea	(ArtKos_BlueSphereCharSprite).l,a0
		jsr	(Kos_Decomp).l
		move.w	a1,d3
		lsr.w	#1,d3
		move.l	#RAM_start&$FFFFFF,d1
		moveq	#0,d2
		jsr	(Add_To_DMA_Queue).l
		lea	(RAM_start+$4000).l,a1
		lea	(ArtKos_BlueSphereNormalText).l,a0
		jsr	(Kos_Decomp).l
		move.l	#(RAM_start+$4000)&$FFFFFF,d1
		move.w	#tiles_to_bytes(ArtTile_BlueSphere_Misc),d2
		move.w	#$6D0,d3
		jsr	(Add_To_DMA_Queue).l

		; the logo on plane B too, in front and in palette line 4, which nothing else uses yet
		lea	(H_scroll_buffer).w,a1
		move.w	#bytesToLcnt(H_scroll_buffer_end-H_scroll_buffer),d0

.hscroll:
		clr.l	(a1)+
		dbf	d0,.hscroll
		move.l	#vdpComm(VRAM_Plane_B_Name_Table,VRAM,WRITE),d0
		bsr.w	BSTitle_ClearPlane
		move.w	#-8,(V_scroll_value_BG).w	; so a row up
		lea	(Pal_SKTitle_SegaBG).l,a0
		lea	(Normal_palette_line_4).w,a1
		lea	(Target_palette_line_4).w,a2
		moveq	#bytesToLcnt($20),d0

.logopalette:
		move.l	(a0),(a1)+
		move.l	(a0)+,(a2)+
		dbf	d0,.logopalette
		lea	(RAM_start+$7400+(10*40*2)).l,a0
		move.l	#vdpComm(BSMENU_LOGO_PLACE,VRAM,WRITE),d0
		moveq	#BSMENU_LOGO_ROWS-1,d1

.logorow:
		move.l	d0,(VDP_control_port).l
		moveq	#40-1,d2

.logocell:
		move.w	(a0)+,d3
		ori.w	#$E000,d3
		move.w	d3,(VDP_data_port).l
		dbf	d2,.logocell
		addi.l	#$800000,d0
		dbf	d1,.logorow
		bsr.w	BSTitle_Wait

		; plane A empties and its palette goes black
		move	#$2700,sr
		move.l	#vdpComm(VRAM_Plane_A_Name_Table,VRAM,WRITE),d0
		bsr.w	BSTitle_ClearPlane
		lea	(Normal_palette).w,a1
		moveq	#bytesToLcnt($60),d0

.black:
		clr.l	(a1)+
		dbf	d0,.black
		bsr.w	BSTitle_Wait

		; the title's planes, still black
		move	#$2700,sr
		lea	(Level_layout_header).w,a1
		lea	(MapEni_BlueSphereTitleFG).l,a0
		move.w	#make_art_tile($000,1,0),d0
		jsr	(Eni_Decomp).l
		lea	(Level_layout_header).w,a1
		move.l	#vdpComm(VRAM_Plane_A_Name_Table+$380,VRAM,WRITE),d0
		moveq	#40-1,d1
		moveq	#16-1,d2
		jsr	(Plane_Map_To_VRAM).l
		lea	(Level_layout_header).w,a1
		lea	(MapEni_BlueSphereTitleBG).l,a0
		move.w	#make_art_tile(ArtTile_BlueSphere_BG,2,0),d0
		jsr	(Eni_Decomp).l
		lea	(Level_layout_header).w,a1
		move.l	#vdpComm(VRAM_Plane_B_Name_Table+$09C,VRAM,WRITE),d0
		moveq	#12-1,d1
		moveq	#8-1,d2
		jsr	(Plane_Map_To_VRAM).l
		lea	(aNoWayNoWayNoWa).l,a1
		bsr.w	BSTitle_Heading
		move.w	#-$10,(V_scroll_value).w

		lea	(Pal_SpheresTitle_1).l,a0
		lea	(Target_palette).w,a1
		moveq	#bytesToLcnt($60),d0		; all but the logo's line

.palette:
		move.l	(a0)+,(a1)+
		dbf	d0,.palette
		clearRAM	Sprite_table_input,(Sprite_table_input_end-Sprite_table_input)
		clearRAM	Player_1,(Kos_decomp_buffer-Player_1)
		jsr	(DCRSDK_LabelBS).l
		jsr	(Init_SpriteTable).l
		clr.w	(Current_zone_and_act).w
		move.l	#Obj_SpheresTitle_4DA30,(Player_2).w
		lea	(Reserved_object_3).w,a1
		lea	(word_4D976).l,a2
		moveq	#4-1,d1

.character:
		move.l	#Obj_DCRSDKBSCharacter,(a1)
		move.l	#Map_BlueSphereCharSprite,mappings(a1)
		move.w	#make_art_tile($0FE,1,0),art_tile(a1)
		move.w	(a2)+,x_pos(a1)
		move.w	(a2)+,y_pos(a1)
		move.w	#$180,priority(a1)
		move.b	#$10,width_pixels(a1)
		move.b	#$10,height_pixels(a1)
		move.b	d1,anim(a1)
		st	prev_anim(a1)
		lea	next_object(a1),a1
		dbf	d1,.character
		jsr	(Process_Sprites).l
		move.w	#$150,(Player_2+y_pos).w	; 2 higher, as on the S3&K title
		jsr	(Render_Sprites).l
		moveq	#signextendB(mus_TitleScreen),d0
		jsr	(Play_Music).l
		move.b	#3,(Life_count).w
		move.w	#BSMENU_DEMO,(Demo_timer).w
		btst	#6,(Graphics_flags).w
		beq.s	.ntsc
		move.w	#BSMENU_DEMO_PAL,(Demo_timer).w

.ntsc:
		clr.w	(Palette_fade_timer).w
		clr.w	(Title_anim_frame).w		; frames since the music started
		tst.b	(DCRSDK_title_skip).w
		beq.s	.loop
		bsr.w	BSTitle_OpenMenu

.loop:
		move.b	#VInt_ID_1A,(V_int_routine).w
		jsr	(Process_Kos_Queue).l
		bsr.w	BSTitle_Wait
		tst.l	(BSMenu).w
		bne.s	.open
		addq.w	#1,(Title_anim_frame).w
		move.b	(Ctrl_1_pressed).w,d0
		or.b	(Ctrl_2_pressed).w,d0
		andi.b	#button_start_mask,d0
		bne.s	.openmenu
		cmpi.w	#BSMENU_OPENS,(Title_anim_frame).w
		blo.s	.fade
		tst.b	(DCRSDK_title_started).w
		beq.s	.openmenu			; PRESS START has no noise
		moveq	#signextendB(sfx_Starpost),d0
		jsr	(Play_SFX).l

.openmenu:
		bsr.w	BSTitle_OpenMenu
		andi.b	#~button_start_mask&$FF,(Ctrl_1_pressed).w
		andi.b	#~button_start_mask&$FF,(Ctrl_2_pressed).w
		bra.s	.risen
; ---------------------------------------------------------------------------

.fade:
		bsr.w	DCRSDK_BSFadeStep
		bra.s	.risen
; ---------------------------------------------------------------------------

.open:
		cmpi.l	#Obj_DCRSDKBSPress,(BSMenu).w
		bne.s	.rise
		tst.b	(DCRSDK_title_started).w
		beq.s	.risen
		bsr.w	BSTitle_OpenMenu		; Start was pressed at it
		bra.s	.risen
; ---------------------------------------------------------------------------

.rise:
		tst.w	(V_scroll_value).w		; it rises into place, as in loc_4CF82
		beq.s	.risen
		addq.w	#1,(V_scroll_value).w
		btst	#0,(V_scroll_value+1).w
		bne.s	.characters
		addq.w	#1,(V_scroll_value_BG).w

.characters:
		lea	(Reserved_object_3).w,a1
		moveq	#4-1,d1

.up:
		subq.w	#1,y_pos(a1)
		lea	next_object(a1),a1
		dbf	d1,.up

.risen:
		jsr	(sub_4CC96).l			; the heading scrolls
		jsr	(Process_Sprites).l
		jsr	(Render_Sprites).l
		jsr	(DCRSDK_TitleBack).l
		jsr	(Process_Kos_Module_Queue).l
		tst.w	(Demo_timer).w
		beq.s	.demo
		tst.l	(BSMenu).w
		beq.w	.loop
		move.b	(Ctrl_1_pressed).w,d0
		or.b	(Ctrl_2_pressed).w,d0
		andi.b	#button_start_mask,d0
		beq.w	.loop
		jmp	(loc_DCRSDK_TitleChosen).l
; ---------------------------------------------------------------------------
; As into a special stage

.demo:
		moveq	#signextendB(cmd_Stop),d0
		jsr	(Play_Music).l
		moveq	#signextendB(sfx_EnterSS),d0
		jsr	(Play_SFX).l
		jsr	(Pal_FadeToWhite).l
		moveq	#BSMENU_WHITE-1,d4

.white:
		move.w	d4,-(sp)
		move.b	#VInt_ID_12,(V_int_routine).w
		jsr	(Wait_VSync).l
		move.w	(sp)+,d4
		dbf	d4,.white
		jmp	(loc_4278).l

; =============== S U B R O U T I N E =======================================

BSTitle_Wait:
		move	#$2300,sr
		move.b	#VInt_ID_1A,(V_int_routine).w
		jmp	(Wait_VSync).l
; End of function BSTitle_Wait

; =============== S U B R O U T I N E =======================================
; d0 = the VDP command for its start

BSTitle_ClearPlane:
		move.l	d0,(VDP_control_port).l
		moveq	#0,d0
		move.w	#bytesToLcnt($1000),d1

.clear:
		move.l	d0,(VDP_data_port).l
		dbf	d1,.clear
		rts
; End of function BSTitle_ClearPlane

; =============== S U B R O U T I N E =======================================
; a1 = the line of big text for the top. Interrupts must be off, and are on afterwards.

BSTitle_Heading:
		move.w	#$100,d2
		move.w	#make_art_tile(ArtTile_BlueSphere_TitleText,0,0),d6
		jmp	(sub_5B318).l
; End of function BSTitle_Heading

; =============== S U B R O U T I N E =======================================

BSTitle_OpenMenu:
		move	#$2700,sr
		move.l	#vdpComm(BSMENU_LOGO_PLACE,VRAM,WRITE),d0	; the logo goes
		moveq	#BSMENU_LOGO_ROWS-1,d1

.logorow:
		move.l	d0,(VDP_control_port).l
		moveq	#(40/2)-1,d2

.logocell:
		move.l	#0,(VDP_data_port).l
		dbf	d2,.logocell
		addi.l	#$800000,d0
		dbf	d1,.logorow
		tst.b	(DCRSDK_title_started).w
		beq.s	.noheading			; NO WAY! goes on by
		lea	(aGetBlueSpheres).l,a1
		bsr.s	BSTitle_Heading

.noheading:
		lea	(Pal_SpheresTitle_1).l,a0
		lea	(Normal_palette).w,a1
		lea	(Target_palette).w,a2
		moveq	#bytesToLcnt($80),d0

.palette:
		move.l	(a0),(a1)+
		move.l	(a0)+,(a2)+
		dbf	d0,.palette
		jsr	(DCRSDK_LabelBSMenu).l
		move.l	#ArtUnc_BSCredit,d1
		move.w	#tiles_to_bytes(BSMENU_ART_TILE),d2
		move.w	#tiles_to_bytes(8+6)/2,d3
		jsr	(Add_To_DMA_Queue).l
		lea	(BSMenu).w,a1
		tst.b	(DCRSDK_title_started).w
		bne.s	.menu
		move.l	#Obj_DCRSDKBSPress,(a1)
		bra.s	.words

.menu:
		move.l	#Obj_DCRSDKBSMenu,(a1)
		clr.b	routine(a1)
		clr.b	bsmenu_hidden(a1)
		move.l	#Obj_DCRSDKBSWords,object_size*2(a1)
		move.b	#1,object_size*2+subtype(a1)
		move.l	#Obj_DCRSDKBSCredit,object_size*5(a1)

.words:
		move.l	#Obj_DCRSDKBSWords,object_size(a1)
		move.l	#Obj_DCRSDKBSBumper,object_size*3(a1)
		move.l	#Obj_DCRSDKBSBumper,object_size*4(a1)
		bset	#0,object_size*4+render_flags(a1)
		jsr	(DCRSDK_TitleUnlocks).l
		move	#$2300,sr
		rts
; End of function BSTitle_OpenMenu

; ---------------------------------------------------------------------------

Obj_DCRSDKBSCharacter:
		lea	(Ani_BlueSphereCharSprite).l,a1
		jsr	(Animate_SpriteIrregularDelay).l
		jmp	(Draw_Sprite).l

; ---------------------------------------------------------------------------
; PRESS START, flashing with its bumpers where the menu's first line will be

bsmenu_hidden =		$38

Obj_DCRSDKBSPress:
		tst.b	routine(a0)
		bne.s	.main
		addq.b	#2,routine(a0)
		jsr	(DCRSDK_TitleStart).l
		move.b	#BSMENU_PRESS,skmenu_page(a0)
		clr.b	skmenu_line(a0)

.main:
		jsr	(DCRSDK_PressStart).l
		jsr	(DCRSDK_PressStartFlash).l
		sne	bsmenu_hidden(a0)
		moveq	#BSMENU_PRESS*2,d0
		bra.s	BSMenu_Stars

; ---------------------------------------------------------------------------

Obj_DCRSDKBSMenu:
		tst.b	routine(a0)
		bne.s	.main
		addq.b	#2,routine(a0)
		jsr	(DCRSDK_TitleStart).l

.main:
		jsr	(DCRSDK_TitleChoose).l
		jsr	(SKMenu_Place).l
		move.b	d0,skmenu_page(a0)
		move.b	d1,skmenu_line(a0)
		add.w	d0,d0
		add.b	d1,d0

BSMenu_Stars:						; their colours
		lsl.w	#3,d0
		lea	.stars(pc,d0.w),a1
		move.l	(a1)+,d0
		move.l	d0,(Normal_palette_line_4+4).w
		move.l	d0,(Target_palette_line_4+4).w
		move.l	(a1),d0
		move.l	d0,(Normal_palette_line_4+$C).w
		move.l	d0,(Target_palette_line_4+$C).w
		rts
; ---------------------------------------------------------------------------
.stars:
		dc.w $E48, $C04, $E00, $800		; Sonic
		dc.w $84E, $40C, $00E, $008		; Knuckles
		dc.w $48E, $04A, $06E, $048		; Tails
		dc.w $666, $222, $444, $000		; Robotnik
		dc.w $6A6, $040, $080, $020		; PRESS START

; ---------------------------------------------------------------------------
; A line of the menu: subtype = which

Obj_DCRSDKBSWords:
		move.l	#Map_BSWords,mappings(a0)
		move.w	#make_art_tile($000,0,1),art_tile(a0)
		move.w	#$120,x_pos(a0)
		moveq	#0,d1
		move.b	subtype(a0),d1
		move.w	d1,d0
		lsl.w	#4,d0
		addi.w	#BSMENU_TOP,d0
		move.w	d0,y_pos(a0)
		move.w	#$80,priority(a0)
		move.b	#$2C,width_pixels(a0)
		move.b	#$10,height_pixels(a0)
		move.b	(BSMenu+skmenu_page).w,d0
		add.b	d0,d0
		add.b	d1,d0
		move.b	d0,mapping_frame(a0)
		tst.b	(BSMenu+bsmenu_hidden).w
		bne.s	.done
		cmpi.b	#3,d0
		bne.s	.draw
		tst.b	(Level_select_flag).w		; no SOUND TEST
		beq.s	.done

.draw:
		jmp	(Draw_Sprite).l

.done:
		rts

; ---------------------------------------------------------------------------
; Obj_SpheresTitle_4D64E

Obj_DCRSDKBSBumper:
		moveq	#0,d0
		move.b	(BSMenu+skmenu_page).w,d0
		add.w	d0,d0
		add.b	(BSMenu+skmenu_line).w,d0
		add.w	d0,d0
		move.w	d0,d1
		add.w	d0,d0
		add.w	d1,d0
		lea	BSBumper_Places(pc),a1		; where it is to be
		adda.w	d0,a1
		move.w	(a1)+,d3
		move.w	(a1)+,d2
		btst	#0,render_flags(a0)
		beq.s	.left
		move.w	(a1),d2

.left:
		tst.b	routine(a0)
		bne.s	.main
		addq.b	#2,routine(a0)
		move.l	#Map_BlueSpheresIcon,mappings(a0)
		move.w	#make_art_tile(ArtTile_BlueSphere_Misc+$4A,3,1),art_tile(a0)
		clr.w	priority(a0)
		move.b	#8,width_pixels(a0)
		move.b	#8,height_pixels(a0)
		move.w	d2,x_pos(a0)
		move.w	d3,y_pos(a0)

.main:
		cmp.w	x_pos(a0),d2
		bne.s	.towardsx
		move.w	x_vel(a0),d0
		addi.w	#$80,d0
		cmpi.w	#$100,d0
		bhi.s	.towardsx
		clr.w	x_vel(a0)
		bra.s	.vertical
; ---------------------------------------------------------------------------

.towardsx:
		moveq	#$40,d1
		cmp.w	x_pos(a0),d2
		bge.s	.rightwards
		neg.w	d1
		tst.w	x_vel(a0)
		bmi.s	.speedx
		bra.s	.fasterx

.rightwards:
		tst.w	x_vel(a0)
		bpl.s	.speedx

.fasterx:
		lsl.w	#2,d1

.speedx:
		add.w	d1,x_vel(a0)

.vertical:
		cmp.w	y_pos(a0),d3
		bne.s	.towardsy
		move.w	y_vel(a0),d0
		addi.w	#$100,d0
		cmpi.w	#$200,d0
		bhi.s	.towardsy
		clr.w	y_vel(a0)
		bra.s	.move
; ---------------------------------------------------------------------------

.towardsy:
		move.w	#$80,d1
		cmp.w	y_pos(a0),d3
		bge.s	.downwards
		neg.w	d1
		tst.w	y_vel(a0)
		bmi.s	.speedy
		bra.s	.fastery

.downwards:
		tst.w	y_vel(a0)
		bpl.s	.speedy

.fastery:
		lsl.w	#2,d1

.speedy:
		add.w	d1,y_vel(a0)

.move:
		jsr	(MoveSprite2).l
		subq.b	#1,anim_frame_timer(a0)
		bpl.s	.draw
		move.b	#3-1,anim_frame_timer(a0)
		addq.b	#1,mapping_frame(a0)
		andi.b	#7,mapping_frame(a0)

.draw:
		tst.b	(BSMenu+bsmenu_hidden).w
		beq.s	.show
		rts

.show:
		jmp	(Draw_Sprite).l
; ---------------------------------------------------------------------------
bsbumper macro line,letters
		dc.w BSMENU_TOP+(line*16)+5, 128+160-(4*letters)-12, 128+160+(4*letters)+12
	endm
BSBumper_Places:
		bsbumper 0,8				; 1 PLAYER
		bsbumper 1,11				; COMPETITION
		bsbumper 0,7				; OPTIONS
		bsbumper 1,10				; SOUND TEST
		bsbumper 0,11				; PRESS START

; ---------------------------------------------------------------------------

Obj_DCRSDKBSCredit:
		move.l	#Map_SKCredit,mappings(a0)
		move.w	#make_art_tile(BSMENU_ART_TILE,0,1),art_tile(a0)
		move.w	#$158,x_pos(a0)
		move.w	#$14C+8,y_pos(a0)
		move.w	#$80,priority(a0)
		move.b	#$C,width_pixels(a0)
		move.b	#4,height_pixels(a0)
		move.l	#.draw,(a0)

.draw:
		jmp	(Draw_Sprite).l

		include "DCRSDK/Blue Sphere Title Data.asm"
