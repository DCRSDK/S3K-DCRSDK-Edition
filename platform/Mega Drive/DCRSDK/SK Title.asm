; ===========================================================================
; DCRSDK Edition: TITLE SCREEN's S&K choice
;
; 68000 version of src/dcrsdk_sk_title.c. Sonic & Knuckles' own title screen,
; SK_Alone_Title_Screen, with this game's choices in place of its turning SONIC and
; KNUCKLES. The menu is in its style: Sonic's page (1 PLAYER, COMPETITION) in blue and
; Knuckles' (OPTIONS, SOUND TEST) in red, the chosen line lit and the other dim, with its
; icon by the chosen one. Between pages it turns as the original does. The logo is 5
; lines higher to make room.
;
; The words go where the art of Sonic and Knuckles' landing was, which nothing shows
; once the menu is up. Each has room for one copy, lit or dim, loaded when it changes.
; 'DCRSDK/tools/build_sk_title_md.py' makes them.
; ===========================================================================

TITLE_SK =		2			; an OPT_TITLE_SCREEN value

SKMENU_CREDIT_TILE =	$33D
SKMENU_WORDS_TILE =	$37F
SKMENU_LOGO_LIFT =	5
SKMENU_SLIDE =		4			; frames to move to the page's other line
SKMENU_TURN =		16			; and to the other page

SKMenu =		Dynamic_object_RAM+(object_size*2)	; the object that chooses. Its variables:
skmenu_page =		$32
skmenu_line =		$33
skmenu_from_page =	$34
skmenu_from_line =	$35
skmenu_moving =		$36			; 0, SKMENU_SLIDE or SKMENU_TURN
skmenu_step =		$37
skmenu_press =		$38			; PRESS START's turn: 1, or $FF while it is off

; =============== S U B R O U T I N E =======================================
; Z set if the title is Sonic & Knuckles' in this game. Keeps every register.

DCRSDK_IsSKTitle:
		cmpi.b	#TITLE_SK,(DCRSDK_options+OPT_TITLE_SCREEN).w
		bne.s	.done
		tst.w	(SK_alone_flag).w

.done:
		rts
; End of function DCRSDK_IsSKTitle

; =============== S U B R O U T I N E =======================================
; The banner has landed: the menu, in place of the original's.

DCRSDK_SKTitleMenu:
		move.l	#Obj_DCRSDKSKMenu,(SKMenu).w
		move.l	#Obj_DCRSDKSKIcon,(SKMenu+object_size).w
		move.l	#Obj_SKTitle_TM,(SKMenu+(object_size*2)).w
		move.l	#Obj_SKTitle_Copyright,(SKMenu+(object_size*3)).w
		lea	(SKMenu+(object_size*4)).w,a1
		moveq	#0,d1

.word:
		move.l	#Obj_DCRSDKSKWord,(a1)
		move.b	d1,subtype(a1)
		lea	object_size(a1),a1
		addq.b	#1,d1
		cmpi.b	#4,d1
		blo.s	.word
		move.l	#Obj_DCRSDKSKCredit,(a1)
		move.l	#ArtUnc_SKCredit,d1
		move.w	#tiles_to_bytes(SKMENU_CREDIT_TILE),d2
		move.w	#tiles_to_bytes(8)/2,d3
		jsr	(Add_To_DMA_Queue).l
		jmp	(DCRSDK_TitleUnlocks).l
; End of function DCRSDK_SKTitleMenu

; ---------------------------------------------------------------------------
; In the slot the screen looks for before it takes Start

Obj_DCRSDKSKMenu:
		tst.b	routine(a0)
		bne.s	.main
		addq.b	#2,routine(a0)
		jsr	(DCRSDK_TitleStart).l
		bsr.w	SKMenu_Place
		move.b	d0,skmenu_page(a0)
		move.b	d1,skmenu_line(a0)
		move.l	#ArtUnc_SKPressStart,d1		; where COMPETITION will be
		move.w	#tiles_to_bytes(SKMENU_WORDS_TILE+SKWORD1_TILE),d2
		move.w	#tiles_to_bytes(SKPRESS_TILES)/2,d3
		jsr	(Add_To_DMA_Queue).l

.main:
		clr.b	skmenu_press(a0)
		jsr	(DCRSDK_PressStart).l
		bne.s	.menu
		tst.b	(DCRSDK_title_started).w
		bne.s	.last				; that was Start: neither shows this frame
		jsr	(DCRSDK_PressStartFlash).l
		bne.s	.last
		move.b	#1,skmenu_press(a0)
		rts
; ---------------------------------------------------------------------------

.last:
		st	skmenu_press(a0)
		rts
; ---------------------------------------------------------------------------

.menu:
		jsr	(DCRSDK_TitleChoose).l
		bsr.s	SKMenu_Place
		cmp.b	skmenu_page(a0),d0
		bne.s	.changed
		cmp.b	skmenu_line(a0),d1
		beq.s	.same

.changed:
		move.w	skmenu_page(a0),skmenu_from_page(a0)	; and the line
		move.b	#SKMENU_SLIDE,skmenu_moving(a0)
		cmp.b	skmenu_page(a0),d0
		beq.s	.slide
		move.b	#SKMENU_TURN,skmenu_moving(a0)

.slide:
		move.b	d0,skmenu_page(a0)
		move.b	d1,skmenu_line(a0)
		clr.b	skmenu_step(a0)

.same:
		move.b	skmenu_moving(a0),d0
		beq.s	.still
		addq.b	#1,skmenu_step(a0)
		cmp.b	skmenu_step(a0),d0
		bhi.s	.still
		clr.b	skmenu_moving(a0)

.still:
		rts
; ---------------------------------------------------------------------------
; d0, d1 = the page and line of Title_screen_option

SKMenu_Place:
		moveq	#0,d0
		move.b	(Title_screen_option).w,d0
		add.w	d0,d0
		move.w	.places(pc,d0.w),d1
		move.w	d1,d0
		lsr.w	#8,d0
		rts
; ---------------------------------------------------------------------------
.places:
		dc.w $000, $001, $101, $100		; 1 PLAYER, COMPETITION, SOUND TEST, OPTIONS

; ---------------------------------------------------------------------------
; The original's icon, by the chosen line

Obj_DCRSDKSKIcon:
		tst.b	(SKMenu+skmenu_press).w
		beq.s	.menu
		rts

.menu:
		tst.b	routine(a0)
		bne.s	.main
		addq.b	#2,routine(a0)
		move.l	#Map_SKTitle_Icon,mappings(a0)
		move.w	#make_art_tile(ArtTile_SKTitle_Menu,0,1),art_tile(a0)
		move.b	(SKMenu+skmenu_page).w,d0
		move.b	d0,anim(a0)
		move.b	d0,prev_anim(a0)
		move.b	#1,anim_frame(a0)

.main:
		moveq	#0,d0
		move.b	(SKMenu+skmenu_page).w,d0
		move.b	(SKMenu+skmenu_line).w,d1
		bsr.s	.place
		tst.b	(SKMenu+skmenu_moving).w
		beq.s	.there
		move.w	d2,d4
		move.w	d3,d5
		moveq	#0,d0
		move.b	(SKMenu+skmenu_from_page).w,d0
		move.b	(SKMenu+skmenu_from_line).w,d1
		bsr.s	.place
		moveq	#0,d0
		move.b	(SKMenu+skmenu_moving).w,d0
		moveq	#0,d1
		move.b	(SKMenu+skmenu_step).w,d1
		sub.w	d2,d4
		muls.w	d1,d4
		divs.w	d0,d4
		add.w	d4,d2
		sub.w	d3,d5
		muls.w	d1,d5
		divs.w	d0,d5
		add.w	d5,d3

.there:
		move.w	d2,x_pos(a0)
		move.w	d3,y_pos(a0)
		move.b	(SKMenu+skmenu_page).w,anim(a0)
		lea	(Ani_SKTitle_Icon).l,a1
		jsr	(Animate_Sprite).l
		jmp	(Draw_Sprite).l
; ---------------------------------------------------------------------------
; d2, d3 = where the icon goes for page d0 and line d1

.place:
		add.w	d0,d0
		add.b	d1,d0
		lsl.w	#2,d0
		move.w	SKMenu_IconPlaces(pc,d0.w),d2
		move.w	SKMenu_IconPlaces+2(pc,d0.w),d3
		rts
; ---------------------------------------------------------------------------
SKMenu_IconPlaces:
		dc.w SKWORD0_X-19, 128+197, SKWORD1_X-19, 128+211
		dc.w SKWORD2_X-22, 128+197, SKWORD3_X-22, 128+211	; Knuckles' fist is wider

; ---------------------------------------------------------------------------
; A word: subtype = page*2+line

Obj_DCRSDKSKWord:
		moveq	#0,d6
		move.b	subtype(a0),d6
		tst.b	routine(a0)
		bne.s	.main
		addq.b	#2,routine(a0)
		move.b	d6,mapping_frame(a0)
		move.l	#Map_SKWords,mappings(a0)
		move.b	#$48,width_pixels(a0)
		move.b	#$10,height_pixels(a0)
		move.b	#1,$30(a0)			; neither copy is loaded yet

.main:
		tst.b	(SKMenu+skmenu_press).w
		beq.s	.menu
		bmi.s	.nopress
		cmpi.b	#1,d6				; COMPETITION's object draws PRESS START
		bne.s	.nopress
		move.l	#Map_SKPressStart,mappings(a0)
		clr.b	mapping_frame(a0)
		move.w	#SKPRESS_X,x_pos(a0)
		move.w	#128+202,y_pos(a0)
		move.w	#make_art_tile(SKMENU_WORDS_TILE+SKWORD1_TILE,0,1),art_tile(a0)
		move.w	#$100,priority(a0)
		jmp	(Draw_Sprite).l
; ---------------------------------------------------------------------------

.nopress:
		rts
; ---------------------------------------------------------------------------

.menu:
		move.l	#Map_SKWords,mappings(a0)
		move.b	d6,mapping_frame(a0)
		cmpi.b	#3,d6
		bne.s	.shown
		tst.b	(Level_select_flag).w		; no SOUND TEST
		beq.w	.done

.shown:
		move.w	d6,d5
		lsr.w	#1,d5				; d5 = its page
		moveq	#0,d1				; how far it is moved
		moveq	#0,d2
		moveq	#0,d3				; whether it is lit
		move.w	#$100,d4			; priority
		cmpi.b	#SKMENU_TURN,(SKMenu+skmenu_moving).w
		beq.s	.turning
		cmp.b	(SKMenu+skmenu_page).w,d5
		bne.w	.done
		bra.s	.new
; ---------------------------------------------------------------------------

.turning:
		moveq	#0,d0
		move.b	(SKMenu+skmenu_step).w,d0
		cmp.b	(SKMenu+skmenu_page).w,d5
		beq.s	.turnnew

; The page it was: back and to the right
		cmpi.w	#15,d0
		bhs.w	.done
		lea	.out(pc),a1
		move.b	(a1,d0.w),d1
		tst.w	d0
		beq.s	.outlow
		cmpi.w	#8,d0
		bhi.s	.outlow
		moveq	#-2,d2

.outlow:
		cmpi.w	#4,d0				; they change places in depth
		bhs.s	.behind
		moveq	#1,d0
		and.w	d6,d0
		cmp.b	(SKMenu+skmenu_from_line).w,d0
		seq	d3
		bra.s	.place
; ---------------------------------------------------------------------------

.turnnew:
		move.w	d0,d1
		mulu.w	#9,d1
		lsr.w	#4,d1
		neg.w	d1
		addi.w	#9,d1
		cmpi.w	#2,d0
		blo.s	.inlow
		cmpi.w	#10,d0
		bhi.s	.inlow
		moveq	#-2,d2

.inlow:
		cmpi.w	#4,d0
		blo.s	.behind

.new:
		moveq	#1,d0
		and.w	d6,d0
		cmp.b	(SKMenu+skmenu_line).w,d0
		seq	d3
		bra.s	.place
; ---------------------------------------------------------------------------

.behind:
		move.w	#$180,d4

.place:
		move.w	d4,priority(a0)
		move.w	d6,d0
		lsl.w	#3,d0
		lea	SKMenu_Words(pc,d0.w),a1
		add.w	(a1)+,d1
		move.w	d1,x_pos(a0)
		add.w	(a1)+,d2
		move.w	d2,y_pos(a0)
		move.w	(a1)+,art_tile(a0)
		cmp.b	$30(a0),d3
		beq.s	.loaded
		move.b	d3,$30(a0)
		move.w	art_tile(a0),d2
		andi.w	#$7FF,d2
		moveq	#0,d1
		move.w	d2,d1
		subi.w	#SKMENU_WORDS_TILE,d1
		lsl.w	#5,d2
		lsl.l	#5,d1
		addi.l	#ArtUnc_SKWords,d1
		tst.b	d3
		beq.s	.dim
		addi.l	#ArtUnc_SKWords_Lit-ArtUnc_SKWords,d1

.dim:
		move.w	(a1),d3
		jsr	(Add_To_DMA_Queue).l

.loaded:
		jmp	(Draw_Sprite).l
; ---------------------------------------------------------------------------

.done:
		rts
; ---------------------------------------------------------------------------
.out:
		dc.b 0, 2, 3, 4, 5, 5, 6, 7, 8, 9, 9, 9, 9, 9, 9, 9
SKMenu_Words:		; x, y, art tile, words of art
		dc.w SKWORD0_X, 128+195, make_art_tile(SKMENU_WORDS_TILE+SKWORD0_TILE,0,1), tiles_to_bytes(SKWORD1_TILE-SKWORD0_TILE)/2
		dc.w SKWORD1_X, 128+210, make_art_tile(SKMENU_WORDS_TILE+SKWORD1_TILE,0,1), tiles_to_bytes(SKWORD2_TILE-SKWORD1_TILE)/2
		dc.w SKWORD2_X, 128+195, make_art_tile(SKMENU_WORDS_TILE+SKWORD2_TILE,1,1), tiles_to_bytes(SKWORD3_TILE-SKWORD2_TILE)/2
		dc.w SKWORD3_X, 128+210, make_art_tile(SKMENU_WORDS_TILE+SKWORD3_TILE,1,1), tiles_to_bytes(SKWORD4_TILE-SKWORD3_TILE)/2

; ---------------------------------------------------------------------------
; "2026 DCRSDK" under the copyright, in this screen's own colours

Obj_DCRSDKSKCredit:
		move.l	#Map_SKCredit,mappings(a0)
		move.w	#make_art_tile(SKMENU_CREDIT_TILE,0,1),art_tile(a0)
		move.w	#$158,x_pos(a0)
		move.w	#$14C+8,y_pos(a0)
		move.w	#$80,priority(a0)
		move.b	#$C,width_pixels(a0)
		move.b	#4,height_pixels(a0)
		move.l	#.draw,(a0)

.draw:
		jmp	(Draw_Sprite).l

		include "DCRSDK/SK Title Data.asm"
ArtUnc_SKWords:
		binclude "DCRSDK/SK Title Words.unc"
ArtUnc_SKPressStart:
		binclude "DCRSDK/SK Press Start.unc"
ArtUnc_SKWords_Lit = ArtUnc_SKWords+tiles_to_bytes(SKWORD4_TILE)
		even
