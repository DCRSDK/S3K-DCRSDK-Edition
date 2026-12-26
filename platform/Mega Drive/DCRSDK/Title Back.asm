; ===========================================================================
; DCRSDK Edition: "PRESS (B) TO EXIT" on the title screens
;
; 68000 version of src/dcrsdk_title_back.c. B on any title goes back to the edition
; selector, as a reset does. The label that says so is four sprites, whose tiles are after
; the sprite table, free on every title. PRESS B TO EXIT set to OFF hides it.
;
; It is in the Mega Drive's 8 greys. Sonic & Knuckles' and Blue Sphere's titles have
; colours nothing uses for them. Sonic 3's and the prototype's do not, but use nothing of
; palette line 4 behind the label. So the greys go there, and a line interrupt under the
; label brings back the title's own colours.
; 'DCRSDK/tools/build_title_back_md.py' makes the art.
; ===========================================================================

LABEL_TILE =		$7E2
LABEL_TILES =		30
LABEL_SPLIT_LINE =	24
LABEL_GREYS =		8
LABEL_KEEP =		$80			; in the maps: the title has the colour already

ExitLabel =		Dynamic_object_RAM+(object_size*20)	; its object. No title uses this slot
label_split =		$2F			; the line interrupt has begun its work
label_colours =		$30			; 8 words: what goes back under the label

; =============== S U B R O U T I N E =======================================
; After a title's objects. If either pad has just pressed B, goes there and never returns.

DCRSDK_TitleBack:
		move.b	(Ctrl_1_pressed).w,d0
		or.b	(Ctrl_2_pressed).w,d0
		btst	#button_B,d0
		bne.s	.back
		rts
; ---------------------------------------------------------------------------

.back:
		moveq	#signextendB(cmd_FadeOut),d0
		jsr	(Play_Music).l
		jsr	(Pal_FadeToBlack).l
		move	#$2700,sr
		jmp	(EntryPoint).l
; End of function DCRSDK_TitleBack

; =============== S U B R O U T I N E =======================================
; The label for each title. All keep the interrupt mask.

DCRSDK_LabelS3K:					; as Sonic comes up: line 4 is all free
		lea	LabelMap_Split(pc),a2
		move.w	#make_art_tile(LABEL_TILE,3,1),d3
		move.w	#128+8,d4
		bsr.w	DCRSDK_LabelLoad
		beq.s	DCRSDK_LabelNone
		lea	(Normal_palette_line_4).w,a1
		bra.w	DCRSDK_LabelGreys
; ---------------------------------------------------------------------------

DCRSDK_Label1103:
		lea	LabelMap_Split(pc),a2
		move.w	#make_art_tile(LABEL_TILE,3,1),d3
		move.w	#128+8,d4
		bsr.w	DCRSDK_LabelLoad
		beq.s	DCRSDK_LabelNone
		lea	(Normal_palette_line_4).w,a1
		bra.s	DCRSDK_LabelSplit
; ---------------------------------------------------------------------------

DCRSDK_LabelS3KTitle:					; with the whole title's colours ready
		tst.l	(ExitLabel).w
		beq.s	DCRSDK_LabelNone
		lea	(Target_palette_line_4).w,a1

; The colours at a1 go to be put back, and the greys in their place
DCRSDK_LabelSplit:
		movem.l	2(a1),d0-d3
		movem.l	d0-d3,(ExitLabel+label_colours).w
		clr.b	(ExitLabel+label_split).w
		lea	LabelMap_Split(pc),a2
		bsr.w	DCRSDK_LabelGreys
		move.l	#DCRSDK_LabelHInt,(H_int_addr).w
		move.w	#$8A00+LABEL_SPLIT_LINE-1,(H_int_counter_command).w
		move.w	(H_int_counter_command).w,(VDP_control_port).l
		move.w	#$8014,(VDP_control_port).l	; line interrupts on

DCRSDK_LabelNone:
		rts
; ---------------------------------------------------------------------------

DCRSDK_LabelSK:						; it comes up out of white
		lea	LabelMap_SK(pc),a2
		move.w	#make_art_tile(LABEL_TILE,2,1),d3
		move.w	#128+8,d4
		bsr.w	DCRSDK_LabelLoad
		beq.s	DCRSDK_LabelNone
		lea	(Target_palette_line_3).w,a1
		bra.w	DCRSDK_LabelGreys
; ---------------------------------------------------------------------------

DCRSDK_LabelBS:						; out of black, level with the copyright
		lea	LabelMap_BS(pc),a2
		move.w	#make_art_tile(LABEL_TILE,0,1),d3
		move.w	#128+204,d4
		bsr.w	DCRSDK_LabelLoad
		beq.s	DCRSDK_LabelNone
		lea	(Target_palette).w,a1
		bra.w	DCRSDK_LabelGreys
; ---------------------------------------------------------------------------

DCRSDK_LabelBSMenu:					; the palette has just been loaded again
		tst.l	(ExitLabel).w
		beq.s	DCRSDK_LabelNone
		lea	LabelMap_BS(pc),a2
		lea	(Normal_palette).w,a1
		bsr.w	DCRSDK_LabelGreys
		lea	(Target_palette).w,a1

; =============== S U B R O U T I N E =======================================
; The greys in the palette line at a1, where the map at a2 has them

DCRSDK_LabelGreys:
		moveq	#0,d1				; black
		moveq	#LABEL_GREYS-1,d2

.grey:
		moveq	#0,d0
		move.b	(a2)+,d0
		bmi.s	.has
		add.w	d0,d0
		move.w	d1,(a1,d0.w)

.has:
		addi.w	#$222,d1
		dbf	d2,.grey
		rts
; End of function DCRSDK_LabelGreys

; =============== S U B R O U T I N E =======================================
; The tiles, in the colours of the map at a2, and the object: d3 = art tile, d4 = height.
; Z set if the label is not to show.

DCRSDK_LabelLoad:
		tst.b	(DCRSDK_options+OPT_TITLE_BACK).w	; 0 in the original game
		beq.w	.done
		lea	ArtKos_ExitLabel(pc),a0
		movem.l	d3-d4/a2,-(sp)
		lea	(Kos_decomp_buffer).w,a1
		jsr	(Kos_Decomp).l
		movem.l	(sp)+,d3-d4/a2
		move	sr,-(sp)
		move	#$2700,sr
		lea	(VDP_data_port).l,a0
		move.l	#vdpComm(tiles_to_bytes(LABEL_TILE),VRAM,WRITE),VDP_control_port-VDP_data_port(a0)
		lea	(Kos_decomp_buffer).w,a1
		move.w	#(LABEL_TILES*$10)-1,d2

.word:
		moveq	#4-1,d1				; a dot is 0, or 1 to 8 for the greys
		move.w	(a1)+,d5

.dot:
		rol.w	#4,d5
		moveq	#$F,d0
		and.w	d5,d0
		beq.s	.clear
		move.b	-1(a2,d0.w),d0
		andi.w	#$F,d0

.clear:
		lsl.w	#4,d6
		or.w	d0,d6
		dbf	d1,.dot
		move.w	d6,(a0)
		dbf	d2,.word
		move	(sp)+,sr

		lea	(ExitLabel).w,a1
		move.l	#Obj_DCRSDKExitLabel,(a1)
		move.l	#Map_ExitLabel,mappings(a1)
		move.w	d3,art_tile(a1)
		move.w	#128+16,x_pos(a1)
		move.w	d4,y_pos(a1)
		move.b	#$78,width_pixels(a1)
		move.b	#$10,height_pixels(a1)
		moveq	#1,d0

.done:
		rts
; End of function DCRSDK_LabelLoad

; ---------------------------------------------------------------------------

Obj_DCRSDKExitLabel:
		jmp	(Draw_Sprite).l			; at priority 0, in front of the title's

Map_ExitLabel:
		dc.w .label-Map_ExitLabel
.label:		dc.w 4
		dc.w $000D, 0, 0
		dc.w $000D, 8, $20
		dc.w $000D, 16, $40
		dc.w $0009, 24, $60

; The colour each grey is in, black to white
LabelMap_Split:	dc.b 1, 2, 3, 4, 5, 6, 7, 8
LabelMap_BS:	dc.b 2, 3, 4, 5, 6, 7, 8, 9
LabelMap_SK:	dc.b 3, LABEL_KEEP+$D, 4, 5, 6, 7, $F, LABEL_KEEP+1

; ---------------------------------------------------------------------------
; Under the label. It comes round again further down, and does the same.

DCRSDK_LabelHInt:
		movem.l	d0-d4/a0,-(sp)
		tst.b	(ExitLabel+label_split).w
		bne.s	.split
		tst.w	(Normal_palette_line_4+2).w	; the screen is still white
		bne.s	.done
		st	(ExitLabel+label_split).w

.split:
		movem.l	(ExitLabel+label_colours).w,d0-d3
		move.l	#vdpComm($0062,CRAM,WRITE),d4
		lea	(VDP_data_port).l,a0

.wait:
		btst	#2,VDP_control_port+1-VDP_data_port(a0)	; between lines
		beq.s	.wait
		move.l	d4,VDP_control_port-VDP_data_port(a0)
		move.l	d0,(a0)
		move.l	d1,(a0)
		move.l	d2,(a0)
		move.l	d3,(a0)

.done:
		movem.l	(sp)+,d0-d4/a0
		rte
; End of function DCRSDK_LabelHInt

; =============== S U B R O U T I N E =======================================
; A fade to black or white has ended, and the title with it

DCRSDK_LabelOff:
		cmpi.l	#DCRSDK_LabelHInt,(H_int_addr).w
		bne.s	.done
		move.w	#$8004,(VDP_control_port).l
		move.l	#HInt,(H_int_addr).w
		move.w	#$8AFF,(H_int_counter_command).w

.done:
		rts
; End of function DCRSDK_LabelOff

; ---------------------------------------------------------------------------
ArtKos_ExitLabel:	binclude "DCRSDK/Exit Label.kos"
		even
