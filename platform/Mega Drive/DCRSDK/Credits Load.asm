; ===========================================================================
; DCRSDK Edition: the ending's and the credits' art, unpacked while the level select is open
;
; CREDITS goes straight to the plane scene, or with seven Super Emeralds to Knuckles' scene
; before it. Either takes most of a second to unpack, so the level select does it in the
; time each frame has over, to wherever nothing is kept while it is open, and the rest is
; done as the screen fades. The first black frame puts it where the scene has it.
; ENDING starts with the same Sky Sanctuary, Knuckles' too, so it takes the first of the
; plane scene's list, and loads the rest as it plays.
; ===========================================================================

; what the level select leaves free
CP_LAYOUT =		$8000			; in RAM: Level_layout_header, $1000 bytes
CP_OBJECTS =		$A800			; HScroll_table to Object_RAM's end, $27C0 of them
CP_state =		ramaddr($FFFFCFC0)	; and after them
CP_BUFFER =		$D000			; Kos_decomp_buffer, which is in use until the screen fades
CP_FREE_1 =		$9A80			; in video memory: after the words' tiles, $B40 bytes
CP_FREE_2 =		$AE40			; after the Master Emerald's, $11C0
CP_FREE_3 =		$D000			; between the planes, $1000

CP_list =		CP_state		; long: the next in the list
CP_start =		CP_state+4		; long: where the archive's first module starts
CP_next =		CP_state+8		; long: where the next one does
CP_from =		CP_state+$C		; long: what is to go to video memory
CP_send =		CP_state+$10		; word: where in video memory, or 0 for nothing
CP_length =		CP_state+$12		; word: in words
CP_modules =		CP_state+$14		; word: how many modules the archive has to come
CP_busy =		CP_state+$16		; byte: one is being unpacked
CP_fading =		CP_state+$17		; byte: the screen is fading, so RAM_start is free
CP_chosen =		CP_state+$18		; long: the list it is doing
CP_STATE_SIZE =		$1C

; A list has archives, each with a line for each module: where it waits, and which of the
; three that is, how long it is, and where it goes in the end
cpplain macro source,place
		dc.l source
		dc.w 0
		dc.l place
	endm
cparchive macro source,modules
		dc.l source+2
		dc.w modules
	endm
cpmodule macro place,kind,length,dest
		dc.w place,kind,length,dest
	endm
CPMODULE_SIZE =		8
CP_RAM =		0
CP_VRAM =		1
CP_STAYS =		2			; in video memory, and there already
CP_AT_FADE =		1			; in place of a source: not before the fade

CP_ListPlane:
		cpplain SSZ2_16x16_Kos,Block_table
		cparchive ArtKosM_EndingMasterEmerald,1
		cpmodule tiles_to_bytes(ArtTile_Ending_MasterEmerald),CP_STAYS,2176,0
		cparchive ArtKosM_SSZ2,4
		cpmodule CP_OBJECTS,CP_RAM,$1000,$0000
		cpmodule CP_OBJECTS+$1000,CP_RAM,$1000,$1000
		cpmodule CP_LAYOUT,CP_RAM,$1000,$2000
		cpmodule CP_OBJECTS+$2000,CP_RAM,1952,$3000

CP_ListPlaneCredits:					; ENDING goes on from CP_ListPlaneFade
		cparchive ArtKosM_SonicPlane,2
		cpmodule CP_FREE_2,CP_VRAM,$1000,tiles_to_bytes(ArtTile_Ending_Plane)
		cpmodule CP_FREE_1,CP_VRAM,352,tiles_to_bytes(ArtTile_Ending_Plane)+$1000
		cparchive ArtKosM_EndingAnimals,1
		cpmodule CP_FREE_1+352,CP_VRAM,2304,tiles_to_bytes(ArtTile_Ending_Animals)
		cparchive ArtKosM_SonicPlaneEnding,2
		cpmodule CP_FREE_3,CP_VRAM,$1000,tiles_to_bytes(ArtTile_Ending_PlaneExtra)
		cpmodule CP_BUFFER,CP_RAM,544,tiles_to_bytes(ArtTile_Ending_PlaneExtra)+$1000

CP_ListPlaneFade:
		dc.l CP_AT_FADE
		cpplain SSZ2_128x128_Kos,RAM_start
		dc.l 0

CP_ListKnuckles:
		cpplain AIZ1_16x16_Primary_Kos,Block_table
		cpplain AIZ1_16x16_MainLevel_Kos,Block_table+$268
		cparchive ArtKosM_EndingMasterEmerald,1
		cpmodule tiles_to_bytes(ArtTile_Ending_MasterEmerald),CP_STAYS,2176,0
		cparchive AIZ1_8x8_Primary_KosM,2
		cpmodule CP_OBJECTS,CP_RAM,$1000,$0000
		cpmodule CP_OBJECTS+$2000,CP_RAM,1984,$1000
		cparchive ArtKosM_SonicPlaneEnding,2
		cpmodule CP_OBJECTS+$1000,CP_RAM,$1000,tiles_to_bytes(ArtTile_Ending_PlaneExtra)
		cpmodule CP_FREE_1,CP_VRAM,544,tiles_to_bytes(ArtTile_Ending_PlaneExtra)+$1000
		cparchive AIZ1_8x8_MainLevel_KosM,4	; the plane's art covers the rest, but for 8 tiles not seen
		cpmodule CP_LAYOUT,CP_RAM,$1000,tiles_to_bytes($0BE)
		cpmodule CP_FREE_2,CP_VRAM,$1000,tiles_to_bytes($0BE)+$1000
		cpmodule CP_FREE_3,CP_VRAM,$1000,tiles_to_bytes($0BE)+$2000
		cpmodule CP_BUFFER,CP_RAM,$600,tiles_to_bytes($0BE)+$3000
		dc.l CP_AT_FADE
		cpplain AIZ1_128x128_Kos,RAM_start
		dc.l 0

; =============== S U B R O U T I N E =======================================
; Starts it again, from the beginning

DCRSDK_CreditsReset:
		clr.w	(Kos_decomp_queue_count).w
		clearRAM CP_state,CP_STATE_SIZE
		bsr.s	CP_List
		move.l	a0,(CP_list).w
		move.l	a0,(CP_chosen).w
		rts
; End of function DCRSDK_CreditsReset

; a0 = the list for the scene there will be. The CHAOS EMERALDS cheat gives its emeralds as
; the scene starts, so with it on it is what says how many there will be
CP_List:
		lea	CP_ListPlane(pc),a0
		move.b	(DCRSDK_options+OPT_CHAOS_EMERALDS).w,d0
		beq.s	.own
		cmpi.b	#7+7,d0
		blo.s	.done
		bra.s	.super
; ---------------------------------------------------------------------------

.own:
		cmpi.b	#7,(Super_emerald_count).w
		blo.s	.done

.super:
		cmpi.w	#3,(Player_option).w		; Knuckles' credits are in Sky Sanctuary
		beq.s	.done
		cmpi.w	#LINE_ENDING,(Level_select_option).w
		beq.s	.done
		lea	CP_ListKnuckles(pc),a0

.done:
		rts
; End of function CP_List

; =============== S U B R O U T I N E =======================================
; Z set if the level select has started ENDING or CREDITS

DCRSDK_EndingChosen:
		cmpi.b	#SELECT_ENDING,(DCRSDK_select_start).w
		beq.s	.done
		cmpi.b	#SELECT_CREDITS,(DCRSDK_select_start).w
		beq.s	.done
		cmpi.b	#SELECT_KNUX_ENDING,(DCRSDK_select_start).w
		beq.s	.done
		cmpi.b	#SELECT_KNUX_CREDITS,(DCRSDK_select_start).w

.done:
		rts
; End of function DCRSDK_EndingChosen

; =============== S U B R O U T I N E =======================================
; In place of Wait_VSync: unpacks until the frame is over

DCRSDK_CreditsWait:
		move	#$2300,sr
		bsr.s	CP_Step
		tst.w	(Kos_decomp_queue_count).w
		beq.s	.wait
		jsr	(Process_Kos_Queue).l
		tst.b	(V_int_routine).w
		bne.s	DCRSDK_CreditsWait
		rts
; ---------------------------------------------------------------------------

.wait:
		jmp	(Wait_VSync).l
; End of function DCRSDK_CreditsWait

; =============== S U B R O U T I N E =======================================
; Finishes with what has been unpacked, and starts the next, if it can

CP_Step:
		tst.w	(Kos_decomp_queue_count).w
		bne.w	.done
		tst.b	(CP_busy).w
		beq.s	.next
		clr.b	(CP_busy).w
		move.l	(Kos_decomp_queue).w,d1		; where it ended; the next is at a multiple of 16
		move.l	(CP_start).w,d0
		sub.l	d1,d0
		andi.l	#$F,d0
		add.l	d0,d1
		move.l	d1,(CP_next).w
		move.w	(CP_send).w,d2
		beq.s	.next
		move.l	(CP_from).w,d1
		andi.l	#$FFFFFF,d1
		move.w	(CP_length).w,d3
		move	#$2700,sr
		jsr	(Add_To_DMA_Queue).l
		move	#$2300,sr

.next:
		tst.w	(DMA_queue).w			; not until it has gone
		bne.w	.done
		bsr.w	CP_List
		cmpa.l	(CP_chosen).w,a0
		beq.s	.same
		tst.b	(CP_fading).w
		bne.s	.same
		bra.w	DCRSDK_CreditsReset		; the other scene, for the line chosen now
; ---------------------------------------------------------------------------

.same:
		cmpi.b	#SELECT_CREDITS,(DCRSDK_select_start).w
		beq.s	.whole				; ENDING does without the rest of the plane scene's
		tst.b	(CP_fading).w
		beq.s	.whole
		move.l	(CP_list).w,d0
		cmpi.l	#CP_ListPlaneCredits,d0
		blo.s	.whole
		cmpi.l	#CP_ListPlaneFade,d0
		bhs.s	.whole
		clr.w	(CP_modules).w
		move.l	#CP_ListPlaneFade,(CP_list).w

.whole:
		movea.l	(CP_list).w,a0
		tst.w	(CP_modules).w
		bne.s	.module
		move.l	(a0)+,d0
		beq.s	.done
		cmpi.l	#CP_AT_FADE,d0
		bne.s	.source
		tst.b	(CP_fading).w
		beq.s	.done
		move.l	a0,(CP_list).w
		bra.s	.next
; ---------------------------------------------------------------------------

.source:
		move.l	d0,(CP_start).w
		move.l	d0,(CP_next).w
		move.w	(a0)+,(CP_modules).w
		bne.s	.module
		movea.l	(a0)+,a2
		clr.w	(CP_send).w
		bra.s	.unpack
; ---------------------------------------------------------------------------

.module:
		move.l	a0,(CP_list).w
		tst.w	2(a0)
		bne.s	.video
		movea.w	(a0),a2
		clr.w	(CP_send).w
		cmpa.w	#Kos_decomp_buffer,a2
		bne.s	.place
		tst.b	(CP_fading).w
		bne.s	.place

.done:
		rts
; ---------------------------------------------------------------------------

.video:
		lea	(Kos_decomp_buffer).w,a2
		tst.b	(CP_fading).w
		beq.s	.notfading
		lea	(RAM_start).l,a2

.notfading:
		move.l	a2,(CP_from).w
		move.w	(a0),(CP_send).w
		move.w	4(a0),d0
		lsr.w	#1,d0
		move.w	d0,(CP_length).w

.place:
		addq.w	#CPMODULE_SIZE,a0
		subq.w	#1,(CP_modules).w

.unpack:
		move.l	a0,(CP_list).w
		movea.l	(CP_next).w,a1
		st	(CP_busy).w
		jmp	(Queue_Kos).l
; End of function CP_Step

; =============== S U B R O U T I N E =======================================
; In place of Pal_FadeToBlack or Pal_FadeToWhite: the fade, with all that is left to unpack

DCRSDK_CreditsLoad:
		st	(CP_fading).w
		move.w	#$40-1,(Palette_fade_info).w
		moveq	#$16-1,d4

.fade:
		move.w	d4,-(sp)
		bsr.s	.frame
		cmpi.b	#SELECT_ENDING,(DCRSDK_select_start).w
		beq.s	.white
		cmpi.b	#SELECT_KNUX_ENDING,(DCRSDK_select_start).w
		beq.s	.white
		jsr	(Pal_ToBlack).l
		bra.s	.faded
; ---------------------------------------------------------------------------

.white:
		jsr	(Pal_ToWhite).l

.faded:
		move.w	(sp)+,d4
		dbf	d4,.fade

.rest:
		tst.b	(CP_busy).w
		bne.s	.more
		tst.w	(DMA_queue).w
		bne.s	.more
		movea.l	(CP_list).w,a0
		tst.l	(a0)
		beq.s	.done

.more:
		bsr.s	.frame
		bra.s	.rest
; ---------------------------------------------------------------------------

.frame:
		move.b	#VInt_ID_16,(V_int_routine).w
		bra.w	DCRSDK_CreditsWait
; ---------------------------------------------------------------------------

.done:
		rts
; End of function DCRSDK_CreditsLoad

; =============== S U B R O U T I N E =======================================
; On the black screen, with the planes cleared: each module to where the scene has it

DCRSDK_CreditsPlace:
		move	#$2700,sr
		stopZ80
		lea	(VDP_control_port).l,a6
		move.w	(VDP_reg_1_command).w,d0
		andi.b	#$BF,d0
		move.w	d0,(a6)
		bsr.w	CP_List

.archive:
		cmpa.l	#CP_ListPlaneCredits,a0
		bne.s	.notplane
		cmpi.b	#SELECT_CREDITS,(DCRSDK_select_start).w
		bne.w	.done				; ENDING has all it starts with

.notplane:
		move.l	(a0)+,d0
		beq.w	.done
		cmpi.l	#CP_AT_FADE,d0
		beq.s	.archive
		move.w	(a0)+,d4
		bne.s	.modules
		addq.w	#4,a0
		bra.s	.archive
; ---------------------------------------------------------------------------

.modules:
		subq.w	#1,d4

.module:
		movem.w	(a0)+,d0-d3			; place, kind, length, destination
		subq.w	#CP_VRAM,d1
		beq.s	.copy
		bhi.s	.next				; it stays
		moveq	#-1,d1
		move.w	d0,d1
		andi.l	#$FFFFFF,d1
		move.w	d2,d0
		move.w	d3,d2
		move.w	d0,d3
		lsr.w	#1,d3
		jsr	(Add_To_DMA_Queue).l
		bra.s	.next
; ---------------------------------------------------------------------------

.copy:
		move.w	#$8F01,(a6)			; a byte at a time
		move.w	#$9300,d1
		move.b	d2,d1
		move.w	d1,(a6)
		lsr.w	#8,d2
		ori.w	#$9400,d2
		move.w	d2,(a6)
		move.w	#$9500,d1
		move.b	d0,d1
		move.w	d1,(a6)
		lsr.w	#8,d0
		ori.w	#$9600,d0
		move.w	d0,(a6)
		move.w	#$97C0,(a6)
		moveq	#0,d1
		move.w	d3,d1
		lsl.l	#2,d1
		lsr.w	#2,d1
		swap	d1				; the address's low 14 bits, then its high 2
		ori.w	#$C0,d1
		move.l	d1,(a6)

.wait:
		move.w	(a6),d0
		btst	#1,d0
		bne.s	.wait
		move.w	#$8F02,(a6)

.next:
		dbf	d4,.module
		bra.w	.archive
; ---------------------------------------------------------------------------

.done:
		jsr	(Process_DMA_Queue).l
		move.w	(VDP_reg_1_command).w,d0
		ori.b	#$40,d0
		move.w	d0,(a6)
		startZ80
		move	#$2300,sr
		rts
; End of function DCRSDK_CreditsPlace
