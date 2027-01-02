; ===========================================================================
; DCRSDK Edition: AMY, after Knuckles on Data Select and the level select
;
; 68000 version of src/dcrsdk_amy.c. She is character 4 in a save slot and starts the
; game as Sonic (Player_option 1), so that every zone, boss and scene follows his route.
; DCRSDK_amy marks that it is her. What is her own goes by that:
;   sprites	her frame for each of Map_Sonic's, over his in ArtTile_Player_1
;   colours	in place of his blues, only where a palette holds exactly those, so that
;		fades, flashes and Super Sonic's cycle stay the game's
;   moves	a lower jump; Up and jump for the Hammer Jump; jump again in the air
;		for the Hammer Spin, falling slowly while it is held. No insta-shield,
;		shield moves, drop dash or peel-out
; and her icons, pictures and art on the other screens.
; Her art is the S2A "Origins Amy" mod's; 'DCRSDK/tools/build_amy_md.py' converts it.
;
; Metal Sonic shares what is here but the moves and her pinks: DCRSDK_amy is $FF for Amy and
; 1 for him, so after a tst.b, beq is neither and bmi is her. What is only his is in
; 'DCRSDK/Metal Sonic.asm'.
; ===========================================================================

AMY_CHARACTER =		4
AMY_FLASH_FRAME =	38			; in Map_SaveScreenAmy, the first of the emeralds on their white frame
METAL_CHARACTER =	5
AMY_HAMMER_JUMP =	1			; DCRSDK_amy_move
AMY_HAMMER_SPIN =	2
AMY_HAMMER_FRAME =	267			; in Amy_Art: 8 for the Jump, then 6 for the Spin
AMY_SPIN_FRAME =	8
AMY_SHOWN =		$400			; in DCRSDK_origins_shown, apart from the Origins art's
AMY_SHOWN_DOOMSDAY =	$600

; =============== S U B R O U T I N E =======================================
; Z clear if Player 1 is Amy or Metal Sonic, and then N set if it is her. Keeps every register.

DCRSDK_IsCharacter:
		tst.b	(DCRSDK_amy).w
		beq.s	.done
		tst.w	(Competition_mode).w
		bne.s	.no
		tst.b	(Player_1+character_id).w
		bne.s	.no
		tst.b	(DCRSDK_amy).w

.done:
		rts
; ---------------------------------------------------------------------------

.no:
		ori	#4,ccr
		rts
; End of function DCRSDK_IsCharacter

; Z clear if Player 1 is Amy
DCRSDK_IsAmy:
		bsr.s	DCRSDK_IsCharacter
		beq.s	.done
		bmi.s	.done
		ori	#4,ccr

.done:
		rts

; Z clear if Player 1 is Metal Sonic
DCRSDK_IsMetal:
		bsr.s	DCRSDK_IsCharacter
		beq.s	.done
		bpl.s	.done
		ori	#4,ccr

.done:
		rts

; =============== S U B R O U T I N E =======================================
; Frame d0 of the list at a1 (Amy_Art and others) to VRAM d2. Its tiles can be in up to four
; places, as frames share them: see DCRSDK/tools/share_frames.py. A DMA cannot cross a 128 KB
; line, so art that does is sent in two.

DCRSDK_AmyArt:
		move.w	d0,d1
		add.w	d0,d0
		add.w	d1,d0
		add.w	d0,d0
		adda.w	d0,a1
		move.l	(a1)+,d1
		move.w	(a1),d3
		bpl.s	DCRSDK_AmyDMA
		movea.l	d1,a1

.run:
		move.w	d3,-(sp)
		move.l	(a1)+,d1
		move.w	(a1)+,d3
		movem.l	d2-d3/a1,-(sp)
		bsr.s	DCRSDK_AmyDMA
		movem.l	(sp)+,d2-d3/a1
		add.w	d3,d3
		add.w	d3,d2
		move.w	(sp)+,d3
		subq.b	#1,d3				; how many are left
		bcc.s	.run
		rts

; d1 = its address, d2 = VRAM, d3 = words
DCRSDK_AmyDMA:
		move.w	d3,d0
		beq.s	.done
		add.w	d0,d0
		neg.w	d0				; bytes, from the end of a 64 KB block
		btst	#16,d1
		beq.s	.whole
		cmp.w	d1,d0				; where it must start to fit
		bhs.s	.whole
		movem.l	d1-d3,-(sp)
		move.w	d1,d3
		neg.w	d3
		lsr.w	#1,d3				; words before the line
		move.w	d3,-(sp)
		jsr	(Add_To_DMA_Queue).l
		moveq	#0,d0
		move.w	(sp)+,d0
		movem.l	(sp)+,d1-d3
		sub.w	d0,d3
		add.w	d0,d0
		add.l	d0,d1
		add.w	d0,d2

.whole:
		jmp	(Add_To_DMA_Queue).l
; ---------------------------------------------------------------------------

.done:
		rts
; End of function DCRSDK_AmyArt

; =============== S U B R O U T I N E =======================================
; For DCRSDK_OriginsPLC: a2 = the object, d0 = its frame, d1 = 1 if that is what it
; shows, d2 = its mappings. Z set if this has loaded her art. Keeps those four.

DCRSDK_AmyPLC:
		cmpi.l	#Amy_Data,d2
		blo.s	.nothers
		cmpi.l	#Metal_Data_End,d2		; his follows hers
		bhs.s	.nothers
		bsr.w	DCRSDK_IsCharacter
		bne.s	.playing
		clr.w	(DCRSDK_origins_shown).w	; his own again
		st	(Player_prev_frame).w
		move.l	#Map_Sonic,d2
		tst.b	(Super_Sonic_Knux_flag).w
		beq.s	.put
		move.l	#Map_SuperSonic,d2

.put:
		move.l	d2,mappings(a2)

.no:
		moveq	#1,d3
		rts
; ---------------------------------------------------------------------------

.nothers:
		bsr.w	DCRSDK_IsCharacter
		beq.s	.no
		cmpi.l	#Map_Sonic,d2
		beq.s	.playing
		cmpi.l	#Map_SuperSonic,d2
		beq.s	.playing
		cmpi.l	#Map_SuperSonicFixed,d2
		beq.s	.playing
		cmpi.l	#Map_OriginsSuper,d2
		bne.s	.no				; a snowboard, say

.playing:
		movem.l	d0-d2/a1-a2,-(sp)
		andi.w	#$FF,d0
		tst.b	(DCRSDK_amy).w
		bmi.s	.amy
		bsr.w	DCRSDK_MetalFrame
		bra.w	.load
; ---------------------------------------------------------------------------

.amy:
		tst.b	(Super_Sonic_Knux_flag).w
		beq.s	.level
		cmpi.b	#$C,(Current_zone).w
		bne.s	.level
		move.w	d0,d3
		subi.w	#$21,d3
		cmpi.w	#$10,d3
		bhs.s	.level

; The Doomsday: she flies with four steps for each of the four angles
		andi.w	#$C,d3
		move.b	(DCRSDK_amy_clock).w,d0
		lsr.w	#2,d0
		andi.w	#3,d0
		move.w	d0,d1
		add.w	d3,d0
		mulu.w	#$31*2,d1
		addi.l	#Amy_DDZ_MAP,d1
		move.l	d1,mappings(a2)
		lea	(Amy_DoomsdayArt).l,a1
		move.w	#AMY_SHOWN_DOOMSDAY,d1
		bra.w	.load
; ---------------------------------------------------------------------------

.level:
		lea	(Amy_Art).l,a1
		move.l	#Amy_Data,d3
		tst.b	d1
		beq.s	.mapped
		movem.l	d0/a1,-(sp)
		jsr	(DCRSDK_AmyIdle).l
		bmi.s	.notidle
		addq.w	#8,sp
		lea	(Amy_Art).l,a1
		move.b	d0,mapping_frame(a2)
		addi.w	#IDLE_AMY_FRAME,d0
		move.l	#Amy_IDLE_MAP,d3
		bra.s	.mapped
; ---------------------------------------------------------------------------

.notidle:
		movem.l	(sp)+,d0/a1
		move.b	(DCRSDK_amy_move).w,d1
		beq.s	.mapped
		cmpi.b	#2,anim(a2)
		bne.s	.mapped
		btst	#Status_InAir,status(a2)
		beq.s	.mapped
		moveq	#0,d0
		move.b	(DCRSDK_amy_clock).w,d0
		subq.b	#AMY_HAMMER_JUMP,d1
		bne.s	.spin
		lsr.w	#1,d0
		andi.w	#7,d0
		bra.s	.hammer
; ---------------------------------------------------------------------------

.spin:
		divu.w	#3*6,d0				; 3 frames each
		swap	d0
		ext.l	d0
		divu.w	#3,d0
		andi.w	#7,d0
		addq.w	#AMY_SPIN_FRAME,d0

.hammer:
		move.b	d0,mapping_frame(a2)
		addi.w	#AMY_HAMMER_FRAME,d0
		move.l	#Amy_HAMMER_MAP,d3

.mapped:
		move.l	d3,mappings(a2)
		move.w	#AMY_SHOWN,d1

.load:
		add.w	d0,d1
		cmp.w	(DCRSDK_origins_shown).w,d1
		beq.s	.loaded
		move.w	d1,(DCRSDK_origins_shown).w
		st	(Player_prev_frame).w		; the original art is no longer there
		move.w	#tiles_to_bytes(ArtTile_Player_1),d2
		bsr.w	DCRSDK_AmyArt

.loaded:
		movem.l	(sp)+,d0-d2/a1-a2
		moveq	#0,d3
		rts
; End of function DCRSDK_AmyPLC

; =============== S U B R O U T I N E =======================================
; In Sonic_Jump. d2 = the jump's speed

DCRSDK_AmyJumpSpeed:
		bsr.w	DCRSDK_IsAmy
		bne.s	.amy
		jmp	(DCRSDK_JumpHeight).l
; ---------------------------------------------------------------------------

.amy:
		tst.b	(Super_Sonic_Knux_flag).w
		beq.s	.normal
		btst	#Status_Underwater,status(a0)
		beq.s	.done

.normal:
		subi.w	#$80,d2

.done:
		rts
; End of function DCRSDK_AmyJumpSpeed

; and once she has jumped
DCRSDK_AmyJump:
		bsr.w	DCRSDK_IsAmy
		beq.s	.done
		clr.b	(DCRSDK_amy_move).w
		btst	#button_up,(Ctrl_1_held_logical).w
		beq.s	.done
		moveq	#$20,d0
		add.b	angle(a0),d0
		andi.b	#$C0,d0
		bne.s	.done
		subi.w	#$400,y_vel(a0)
		clr.b	jumping(a0)			; letting go of the button does not cut it short
		move.b	#AMY_HAMMER_JUMP,(DCRSDK_amy_move).w
		clr.b	(DCRSDK_amy_clock).w

.done:
		rts
; End of function DCRSDK_AmyJump

; =============== S U B R O U T I N E =======================================
; Each frame that she is in the air

DCRSDK_AmyInAir:
		move.b	(DCRSDK_amy_move).w,d0
		beq.s	.done
		cmpi.b	#AMY_HAMMER_SPIN,d0
		bhi.s	.done				; Metal Sonic's
		subq.b	#AMY_HAMMER_JUMP,d0
		bne.s	.spin
		tst.w	y_vel(a0)
		bmi.s	.done

.stop:
		clr.b	(DCRSDK_amy_move).w

.done:
		rts
; ---------------------------------------------------------------------------

.spin:
		move.b	(Ctrl_1_held_logical).w,d0
		andi.b	#button_A_mask|button_B_mask|button_C_mask,d0
		beq.s	.stop
		moveq	#$30,d0				; of the $38 that she is about to fall
		btst	#Status_Underwater,status(a0)
		beq.s	.dry
		moveq	#$C,d0				; or $10

.dry:
		sub.w	d0,y_vel(a0)
		rts
; End of function DCRSDK_AmyInAir

; =============== S U B R O U T I N E =======================================
; Jump pressed in the air. d0 = 0 if she is not playing, 1 if this has done it, or -1 if
; she turns Super.

DCRSDK_AmyAirMove:
		moveq	#0,d0
		bsr.w	DCRSDK_IsAmy
		beq.s	.done
		tst.b	(DCRSDK_amy_move).w
		bne.s	.did
		tst.b	(Super_Sonic_Knux_flag).w
		bne.s	.hammer
		jsr	(DCRSDK_SonicCanTransform).l
		beq.s	.hammer
		moveq	#-1,d0

.done:
		tst.w	d0
		rts
; ---------------------------------------------------------------------------

.hammer:
		move.b	#1,double_jump_flag(a0)
		move.b	#AMY_HAMMER_SPIN,(DCRSDK_amy_move).w
		clr.b	(DCRSDK_amy_clock).w
		move.w	#8,y_vel(a0)
		moveq	#signextendB(sfx_Roll),d0
		jsr	(Play_SFX).l

.did:
		moveq	#1,d0
		rts
; End of function DCRSDK_AmyAirMove

; =============== S U B R O U T I N E =======================================
; Every frame of a level: her colours, and the end of a hammer move

DCRSDK_AmyFrame:
		tst.b	(DCRSDK_amy).w
		beq.w	.done
		bsr.w	DCRSDK_IsCharacter
		sne	d5				; if Player 1 is Knuckles in a scene, Sonic's go back
		bsr.w	DCRSDK_CharacterColours
		tst.b	d5
		bne.s	.hers
		exg	a2,a3

.hers:
		lea	(Normal_palette).w,a1
		bsr.w	DCRSDK_AmySwap
		lea	(Target_palette).w,a1
		bsr.w	DCRSDK_AmySwap
		tst.b	(DCRSDK_amy).w
		bpl.w	.dry				; the rest is hers: under water he keeps Sonic's

		; the ending's far plane: only the figure on it uses colours 2 and 3 of this line
		lea	(Normal_palette_line_2).w,a1
		cmpi.w	#$00E,4*2(a1)
		bne.s	.notplane
		cmpi.w	#$008,5*2(a1)
		bne.s	.notplane
		cmpi.w	#$0AE,7*2(a1)
		bne.s	.notplane
		cmpi.w	#$222,13*2(a1)
		bne.s	.notplane
		cmpi.l	#$0C420822,2*2(a1)
		bne.s	.notplane
		move.l	#$0E6E084A,2*2(a1)

.notplane:

		; the slot machine stage: a blue in palette line 2, where that is still fading in too
		lea	(Target_palette_line_2).w,a1
		bsr.s	.slots
		lea	(Normal_palette_line_2).w,a1
		bsr.s	.slots
		bra.s	.noslots
; ---------------------------------------------------------------------------

.slots:
		cmpi.w	#$408,$12(a1)
		bne.s	.slotsdone
		cmpi.w	#$E42,$16(a1)
		bne.s	.slotsdone
		cmpi.w	#$E80,$14(a1)
		bne.s	.slotsdone
		move.w	#$E6E,$14(a1)

.slotsdone:
		rts
; ---------------------------------------------------------------------------

.noslots:
		; under water
		move.l	(Water_palette_data_addr).w,d0
		beq.s	.dry
		lea	(Amy_WATER).l,a4
		moveq	#(AMY_WATER_SIZE/10)-1,d1
		move.w	(Current_zone_and_act).w,d2

.zone:
		cmp.w	(a4)+,d2
		beq.s	.water
		addq.w	#8,a4
		dbf	d1,.zone
		bra.s	.dry
; ---------------------------------------------------------------------------

.water:
		movea.l	d0,a2				; Sonic's
		lea	-8(sp),sp
		movea.l	sp,a1
		move.l	4(a2),(a1)+
		move.w	8(a2),(a1)+
		move.w	$E(a2),(a1)+
		movea.l	sp,a2
		movea.l	a4,a3
		tst.b	d5
		bne.s	.herwater
		exg	a2,a3

.herwater:
		lea	(Water_palette).w,a1
		bsr.s	DCRSDK_AmySwap
		lea	(Target_water_palette).w,a1
		bsr.s	DCRSDK_AmySwap
		lea	8(sp),sp

.dry:
		addq.b	#1,(DCRSDK_amy_clock).w
		lea	(Player_1).w,a2
		tst.b	d5
		beq.s	.nomove
		cmpi.l	#Map_Sonic,mappings(a2)		; something put his back, such as a scene's end
		bne.s	.mapped
		tst.b	(Super_Sonic_Knux_flag).w
		bne.s	.mapped
		moveq	#0,d0
		move.b	mapping_frame(a2),d0
		moveq	#0,d1
		move.l	#Map_Sonic,d2
		bsr.w	DCRSDK_AmyPLC

.mapped:
		cmpi.b	#2,routine(a2)
		bne.s	.nomove
		btst	#Status_InAir,status(a2)
		beq.s	.nomove
		cmpi.b	#2,anim(a2)
		beq.s	.done

.nomove:
		clr.b	(DCRSDK_amy_move).w

.done:
		rts
; End of function DCRSDK_AmyFrame

Pal_AmySonic:
		dc.w $E66, $C42, $822, $008		; colours 2, 3, 4 and 7 of Pal_SonicTails

; a2 = those and a3 = who is playing's
DCRSDK_CharacterColours:
		lea	Pal_AmySonic(pc),a2
		lea	(Amy_Colours).l,a3
		tst.b	(DCRSDK_amy).w
		bmi.s	.done
		lea	(Metal_Colours).l,a3

.done:
		rts

; =============== S U B R O U T I N E =======================================
; In the palette line at a1, colours 2, 3 and 4 become a3's where all three are a2's, and
; so does 7. All three, because a fade takes hers one at a time through one of his.

DCRSDK_AmySwap:
		move.l	(a2),d0
		cmp.l	2*2(a1),d0
		bne.s	.notblues
		move.w	4(a2),d0
		cmp.w	4*2(a1),d0
		bne.s	.notblues
		move.l	(a3),2*2(a1)
		move.w	4(a3),4*2(a1)

.notblues:
		move.w	6(a2),d0
		cmp.w	7*2(a1),d0
		bne.s	.done
		move.w	6(a3),7*2(a1)

.done:
		rts
; End of function DCRSDK_AmySwap

; =============== S U B R O U T I N E =======================================
; In Queue_Kos_Module: a1 = the art and d2 its place in VRAM. "AMY" on the results, and
; the ending's plane, whose small figures are changed as it is loaded.

DCRSDK_AmyKosModule:
		tst.b	(DCRSDK_amy).w
		beq.s	.done
		cmpa.l	#ArtKosM_ResultsSONIC,a1
		bne.s	.notresults
		lea	(Amy_RESULTS_KOSM).l,a1
		tst.b	(DCRSDK_amy).w
		bmi.s	.done
		lea	(Metal_RESULTS_KOSM).l,a1
		rts
; ---------------------------------------------------------------------------

.notresults:
		cmpa.l	#ArtKosM_SonicPlaneEnding,a1
		bne.s	.notplane
		move.w	d2,(DCRSDK_amy_plane).w
		rts
; ---------------------------------------------------------------------------

.notplane:
		movem.l	d0-d1,-(sp)
		moveq	#0,d0
		move.w	(DCRSDK_amy_plane).w,d0
		beq.s	.keep
		moveq	#0,d1
		move.w	d2,d1
		addi.l	#$1000,d1
		cmp.l	d0,d1
		bls.s	.keep				; before it
		subi.l	#$1000,d1
		addi.l	#tiles_to_bytes(145),d0
		cmp.l	d0,d1
		bhs.s	.keep				; after it
		clr.w	(DCRSDK_amy_plane).w

.keep:
		movem.l	(sp)+,d0-d1

.done:
		rts
; End of function DCRSDK_AmyKosModule

; =============== S U B R O U T I N E =======================================
; In Process_Kos_Module_Queue, with a module unpacked: d2 = where in VRAM it is about to
; go, d3 = its words. Keeps every register.

DCRSDK_AmyKosUnpacked:
		tst.w	(DCRSDK_amy_plane).w
		beq.w	.done
		tst.b	(DCRSDK_amy).w
		beq.w	.done
		movem.l	d0-d7/a0-a2,-(sp)
		moveq	#111,d4				; her small standing figure, 6 whole tiles
		lea	(Amy_END_STAND).l,a0
		tst.b	(DCRSDK_amy).w
		bmi.s	.stand
		lea	(Metal_END_STAND).l,a0

.stand:
		bsr.w	.tile
		bne.s	.nextstand
		movea.l	a0,a2
		moveq	#bytesToLcnt($20),d0

.copy:
		move.l	(a2)+,(a1)+
		dbf	d0,.copy

.nextstand:
		lea	$20(a0),a0
		addq.w	#1,d4
		cmpi.w	#111+6,d4
		blo.s	.stand

		tst.b	(DCRSDK_amy).w
		bpl.w	.metal
		lea	(Amy_END_RIDERS).l,a0		; a byte for each pixel
		moveq	#87,d4				; on the wing: the left 4 of the tile's last rows
		bsr.w	.tile
		bne.s	.cockpit
		moveq	#0,d5
		bsr.s	.erase
		lea	3*4(a1),a1
		moveq	#5-1,d5

.wing:
		moveq	#4-1,d6
		moveq	#$C,d1				; the pixel's place in the row

.wingpixel:
		moveq	#0,d0
		move.b	(a0)+,d0
		beq.s	.clear
		moveq	#$F,d2
		lsl.w	d1,d0
		lsl.w	d1,d2
		not.w	d2
		and.w	d2,(a1)
		or.w	d0,(a1)

.clear:
		subq.w	#4,d1
		dbf	d6,.wingpixel
		addq.w	#4,a1
		dbf	d5,.wing

.cockpit:
		lea	(Amy_END_RIDERS+20).l,a0
		moveq	#90,d4				; in the cockpit: the last 2 of rows 1 and 2
		bsr.s	.tile
		bne.s	.finished
		moveq	#2-1,d5

.head:
		move.b	(a0)+,d0
		lsl.b	#4,d0
		or.b	(a0)+,d0
		move.b	d0,7(a1)
		addq.w	#4,a1
		dbf	d5,.head

.finished:
		movem.l	(sp)+,d0-d7/a0-a2

.done:
		rts
; ---------------------------------------------------------------------------
; Metal Sonic on the wing: the left 4 pixels of the tile's last 4 rows are all his. Tails'
; cockpit is as it was.

.metal:
		lea	(Metal_END_RIDER).l,a0
		moveq	#87,d4
		bsr.s	.tile
		bne.s	.finished
		lea	4*4(a1),a1
		moveq	#4-1,d5

.metalrow:
		moveq	#4-1,d6
		moveq	#0,d0

.metalpixel:
		lsl.w	#4,d0
		or.b	(a0)+,d0
		dbf	d6,.metalpixel
		move.w	d0,(a1)
		addq.w	#4,a1
		dbf	d5,.metalrow
		bra.s	.finished
; ---------------------------------------------------------------------------

.erase:
		andi.w	#$F000,4*4(a1)			; pixels 1 to 3 of rows 4 to 7
		andi.w	#$F000,5*4(a1)
		andi.w	#$F000,6*4(a1)
		andi.w	#$F000,7*4(a1)
		rts
; ---------------------------------------------------------------------------
; a1 = where tile d4 of the plane's art is, if it is in this module (Z set). d2 and d3 are
; on the stack as they came.

.tile:
		moveq	#0,d0
		move.w	(DCRSDK_amy_plane).w,d0
		move.w	d4,d1
		lsl.w	#5,d1
		add.w	d1,d0				; its place in VRAM
		moveq	#0,d1
		move.w	4+(2*4)+2(sp),d1		; the module's
		sub.l	d1,d0
		bmi.s	.elsewhere
		moveq	#0,d1
		move.w	4+(3*4)+2(sp),d1
		add.l	d1,d1
		cmp.l	d1,d0
		bhs.s	.elsewhere
		lea	(Kos_decomp_buffer).w,a1
		adda.w	d0,a1
		moveq	#0,d0
		rts
; ---------------------------------------------------------------------------

.elsewhere:
		moveq	#1,d0
		rts
; End of function DCRSDK_AmyKosUnpacked

; =============== S U B R O U T I N E =======================================
; The signpost's Perform_DPLC. a2 = its art and list; her face is in place of Sonic's

DCRSDK_AmySignpost:
		tst.b	(DCRSDK_amy).w
		beq.s	.done
		tst.b	mapping_frame(a0)
		bne.s	.done
		lea	.sign(pc),a2
		tst.b	(DCRSDK_amy).w
		bmi.s	.done
		lea	.metalsign(pc),a2

.done:
		rts
; ---------------------------------------------------------------------------
.sign:
		dc.l Amy_SIGN_ART-tiles_to_bytes($20), DPLC_EndSigns
.metalsign:
		dc.l Metal_SIGN_ART-tiles_to_bytes($20), DPLC_EndSigns

; =============== S U B R O U T I N E =======================================
; The slot machine: a2 = the reel's picture d0>>9, which 1 is Sonic's face

DCRSDK_AmySlot:
		tst.b	(DCRSDK_amy).w
		beq.s	.done
		cmpi.w	#$200,d0
		bne.s	.done
		lea	(Amy_SLOT_ART).l,a2
		tst.b	(DCRSDK_amy).w
		bmi.s	.done
		lea	(Metal_SLOT_ART).l,a2

.done:
		rts
; End of function DCRSDK_AmySlot

; =============== S U B R O U T I N E =======================================
; Blue Sphere. a0 = the player, d4 = VRAM. Z clear if this has loaded her art

DCRSDK_AmyBlueSphere:
		tst.b	(DCRSDK_amy).w
		beq.w	.done
		cmpi.w	#1,(Player_mode).w
		bhi.s	.no
		lea	(Amy_BS_PALETTE).l,a2		; where its palettes have Sonic's colours
		tst.b	(DCRSDK_amy).w
		bmi.s	.colours
		lea	(Metal_BS_PALETTE).l,a2

.colours:
		lea	.sonic(pc),a3

.colour:
		move.w	(a3)+,d0
		bmi.s	.coloured
		move.w	(a3)+,d1
		lea	(Normal_palette).w,a1
		cmp.w	(a1,d0.w),d1
		bne.s	.target
		move.w	(a2,d0.w),(a1,d0.w)

.target:
		lea	(Target_palette).w,a1
		cmp.w	(a1,d0.w),d1
		bne.s	.colour
		move.w	(a2,d0.w),(a1,d0.w)
		bra.s	.colour
; ---------------------------------------------------------------------------

.coloured:
		moveq	#0,d0
		move.b	mapping_frame(a0),d0
		cmp.b	$3A(a0),d0
		beq.s	.did
		move.b	d0,$3A(a0)
		move.w	d4,d2
		lea	(Amy_BSArt).l,a1
		tst.b	(DCRSDK_amy).w
		bmi.s	.art
		lea	(Metal_BSArt).l,a1

.art:
		bsr.w	DCRSDK_AmyArt

.did:
		moveq	#1,d0
		rts
; ---------------------------------------------------------------------------

.no:
		moveq	#0,d0

.done:
		rts
; ---------------------------------------------------------------------------
.sonic:			; places and colours
		dc.w 8*2,$E44, 9*2,$E22, 10*2,$A02, 11*2,$400, 13*2,$248, 15*2,$A66, -1
; End of function DCRSDK_AmyBlueSphere

; =============== S U B R O U T I N E =======================================
; Special Stage results: her waving figure over his, and her colours

DCRSDK_AmyResults:
		tst.b	(DCRSDK_amy).w
		beq.s	DCRSDK_AmyWriteVRAM.done
		lea	(Amy_SSR_ICON).l,a1
		tst.b	(DCRSDK_amy).w
		bmi.s	.icon
		lea	(Metal_SSR_ICON).l,a1

.icon:
		move.w	#AMY_SSR_ICON_SIZE,d1
		move.l	#vdpComm(tiles_to_bytes($59D),VRAM,WRITE),d0
		bsr.s	DCRSDK_AmyWriteVRAM

DCRSDK_AmyColours:
		bsr.w	DCRSDK_CharacterColours
		lea	(Normal_palette).w,a1
		bsr.w	DCRSDK_AmySwap
		lea	(Target_palette).w,a1
		bra.w	DCRSDK_AmySwap

; a1 = art, d1 = bytes, d0 = the VDP command for its place
DCRSDK_AmyWriteVRAM:
		move	sr,-(sp)
		move	#$2700,sr
		move.l	d0,(VDP_control_port).l
		lsr.w	#1,d1
		subq.w	#1,d1

.copy:
		move.w	(a1)+,(VDP_data_port).l
		dbf	d1,.copy
		move	(sp)+,sr

.done:
		rts

; =============== S U B R O U T I N E =======================================
; The continue screen's icons. Its palette goes to the target palette afterwards.

DCRSDK_AmyContinue:
		tst.b	(DCRSDK_amy).w
		beq.s	DCRSDK_AmyWriteVRAM.done
		lea	(Amy_CONTINUE_ICONS).l,a1
		tst.b	(DCRSDK_amy).w
		bmi.s	.icons
		lea	(Metal_CONTINUE_ICONS).l,a1

.icons:
		move.w	#AMY_CONTINUE_ICONS_SIZE,d1
		move.l	#vdpComm(tiles_to_bytes(ArtTile_Continue_Icons),VRAM,WRITE),d0
		bra.s	DCRSDK_AmyWriteVRAM

DCRSDK_AmyContinuePalette:
		tst.b	(DCRSDK_amy).w
		bne.s	DCRSDK_AmyColours
		rts

; =============== S U B R O U T I N E =======================================
; IceCap's snowboard. Z clear if this has loaded her art

DCRSDK_AmySnowboard:
		bsr.w	DCRSDK_IsCharacter
		beq.s	.done
		bmi.s	.amy
		move.l	#Metal_SB_MAP,mappings(a0)
		bra.s	.mapped
; ---------------------------------------------------------------------------

.amy:
		move.l	#Amy_SB_MAP,mappings(a0)

.mapped:
		moveq	#0,d0
		move.b	mapping_frame(a0),d0
		cmp.b	$32(a0),d0
		beq.s	.did
		move.b	d0,$32(a0)
		lea	(Amy_SnowboardArt).l,a1
		tst.b	(DCRSDK_amy).w
		bmi.s	.art
		lea	(Metal_SnowboardArt).l,a1

.art:
		move.w	#tiles_to_bytes(ArtTile_Player_1),d2
		bsr.w	DCRSDK_AmyArt

.did:
		moveq	#1,d0

.done:
		rts
; End of function DCRSDK_AmySnowboard

; =============== S U B R O U T I N E =======================================
; The ending's pose. d0 = whose it is, 0 for Tails. a1 = its art

DCRSDK_AmyPoseArt:
		tst.w	d0
		beq.s	.done
		bsr.w	DCRSDK_IsCharacter
		beq.s	.done
		bpl.s	.metal
		lea	(Amy_POSE_KOSM).l,a1

.done:
		rts
; ---------------------------------------------------------------------------

.metal:
		lea	(Metal_POSE_KOSM).l,a1
		rts
; End of function DCRSDK_AmyPoseArt

; a1 = its palette, and a0 = the object, which has its mappings
DCRSDK_AmyPose:
		tst.w	d0
		beq.s	.done
		bsr.w	DCRSDK_IsCharacter
		beq.s	.done
		bpl.s	.metal
		move.l	#Amy_POSE_MAP,mappings(a0)
		lea	(Amy_POSE_PALETTE).l,a1
		cmpi.w	#8,d0				; Super: the colours that its flash starts from
		bne.s	.done
		lea	(Amy_POSE_SUPER_PALETTE).l,a1
		rts
; ---------------------------------------------------------------------------

.metal:
		move.l	#Metal_POSE_MAP,mappings(a0)
		lea	(Metal_POSE_PALETTE).l,a1
		cmpi.w	#8,d0
		bne.s	.done
		lea	(Metal_POSE_SUPER_PALETTE).l,a1

.done:
		rts

; =============== S U B R O U T I N E =======================================
; Sonic's figure on the last logo, a0. Loaded when its frame changes, and now and then in
; case the logo's own art was still on its way.

DCRSDK_AmyLogoStart:
		st	(DCRSDK_amy_logo).w
		clr.b	(DCRSDK_amy_logo_clock).w

DCRSDK_AmyLogo:
		tst.b	(DCRSDK_amy).w
		beq.s	.done
		bmi.s	.amy
		move.l	#Metal_LOGO_MAP,mappings(a0)
		bra.s	.mapped
; ---------------------------------------------------------------------------

.amy:
		move.l	#Amy_LOGO_MAP,mappings(a0)

.mapped:
		moveq	#0,d0
		move.b	mapping_frame(a0),d0
		cmpi.w	#4,d0
		bhi.s	.done
		cmp.b	(DCRSDK_amy_logo).w,d0
		bne.s	.load
		addq.b	#1,(DCRSDK_amy_logo_clock).w
		moveq	#$1F,d1
		and.b	(DCRSDK_amy_logo_clock).w,d1
		bne.s	.done

.load:
		move.b	d0,(DCRSDK_amy_logo).w
		lea	(Amy_LogoArt).l,a1
		tst.b	(DCRSDK_amy).w
		bmi.s	.art
		lea	(Metal_LogoArt).l,a1

.art:
		move.w	#tiles_to_bytes(ArtTile_Ending_S3Sprites+167),d2
		bra.w	DCRSDK_AmyArt

.done:
		rts
; End of function DCRSDK_AmyLogo

; =============== S U B R O U T I N E =======================================
; Data Select. d0 = a character: the frame of their picture. With AMY or METAL SONIC off, a
; save of theirs shows and plays as Sonic.

DCRSDK_SaveCharacterFrame:
		cmpi.w	#AMY_CHARACTER,d0
		blo.s	.original
		addi.w	#$24-AMY_CHARACTER-4,d0		; hers, then his, after the game's own

.original:
		addq.w	#4,d0
		rts

; Keeps d0 to a character there is
DCRSDK_SaveCharacter:
		bsr.s	DCRSDK_SaveOffered
		bne.s	.done
		moveq	#1,d0

.done:
		rts

; Z clear if character d0 can be chosen
DCRSDK_SaveOffered:
		cmpi.w	#AMY_CHARACTER,d0
		blo.s	.yes
		beq.s	.amy
		cmpi.w	#METAL_CHARACTER,d0
		bhi.s	.no
		tst.b	(DCRSDK_options+OPT_PLAY_AS_METAL).w
		rts
; ---------------------------------------------------------------------------

.amy:
		tst.b	(DCRSDK_options+OPT_PLAY_AS_AMY).w
		rts
; ---------------------------------------------------------------------------

.yes:
		andi	#~4,ccr
		rts
; ---------------------------------------------------------------------------

.no:
		ori	#4,ccr
		rts

; The character after d0, or before it, going round
DCRSDK_SaveCharacterNext:
		addq.w	#1,d0
		cmpi.w	#METAL_CHARACTER,d0
		bls.s	.inrange
		moveq	#0,d0

.inrange:
		bsr.s	DCRSDK_SaveOffered
		beq.s	DCRSDK_SaveCharacterNext
		rts

DCRSDK_SaveCharacterBefore:
		subq.w	#1,d0
		bpl.s	.inrange
		moveq	#METAL_CHARACTER,d0

.inrange:
		bsr.s	DCRSDK_SaveOffered
		beq.s	DCRSDK_SaveCharacterBefore
		rts

; The level select's number after d0. It has no gaps: with AMY off, 04 is Metal Sonic.
DCRSDK_LevelSelectNext:
		addq.w	#1,d0
		moveq	#3,d1
		tst.b	(DCRSDK_options+OPT_PLAY_AS_AMY).w
		beq.s	.noamy
		addq.w	#1,d1

.noamy:
		tst.b	(DCRSDK_options+OPT_PLAY_AS_METAL).w
		beq.s	.nometal
		addq.w	#1,d1

.nometal:
		cmp.w	d1,d0
		bls.s	.done
		moveq	#0,d0

.done:
		rts

; Starts the game as that number
DCRSDK_LevelSelectStart:
		cmpi.w	#AMY_CHARACTER,d0
		bne.s	DCRSDK_StartAs
		tst.b	(DCRSDK_options+OPT_PLAY_AS_AMY).w
		bne.s	DCRSDK_StartAs
		moveq	#METAL_CHARACTER,d0

; or as character d0
DCRSDK_StartAs:
		bsr.s	DCRSDK_SaveCharacter
		clr.b	(DCRSDK_amy).w
		cmpi.w	#AMY_CHARACTER,d0
		blo.s	.start
		bne.s	.metal
		st	(DCRSDK_amy).w
		bra.s	.sonic
; ---------------------------------------------------------------------------

.metal:
		move.b	#1,(DCRSDK_amy).w

.sonic:
		moveq	#1,d0				; Sonic's route

.start:
		move.w	d0,(Player_option).w
		rts
; End of function DCRSDK_StartAs

; =============== S U B R O U T I N E =======================================
; Their pictures and lives blocks, where nothing else is on that screen

DCRSDK_AmySaveArt:
		tst.b	(DCRSDK_options+OPT_PLAY_AS_METAL).w
		beq.s	.nometal
		lea	(Metal_DS_TILES).l,a1
		move.w	#METAL_DS_TILES_SIZE,d1
		move.l	#vdpComm(tiles_to_bytes($4EA),VRAM,WRITE),d0
		bsr.w	DCRSDK_AmyWriteVRAM

.nometal:
		tst.b	(DCRSDK_options+OPT_PLAY_AS_AMY).w
		beq.w	DCRSDK_AmyWriteVRAM.done
		clr.w	(Emerald_flicker_flag).w	; no flash before the first one
		lea	(Amy_DS_TILES).l,a1
		move.w	#AMY_DS_TILES_SIZE,d1
		move.l	#vdpComm(tiles_to_bytes($79C),VRAM,WRITE),d0
		bra.w	DCRSDK_AmyWriteVRAM

; =============== S U B R O U T I N E =======================================
; In Obj_SaveScreen_Emeralds. The emeralds flash by their palette line going white, but
; Amy's pinks are in it and have to stay, and the purple emerald and a little of the red one
; are in the same three colours. All the emeralds have one shape, so on the white frame
; those two are drawn with the blue one's tiles, which are all white then.
; d6 = an emerald's frame. Trashes d5.

DCRSDK_AmyEmeraldFlash:
		tst.b	(DCRSDK_options+OPT_PLAY_AS_AMY).w
		beq.s	.done
		cmpi.w	#2,(Emerald_flicker_flag).w	; the next frame is the white one
		bne.s	.done
		moveq	#AMY_FLASH_FRAME,d5
		cmpi.b	#$12,d6				; Chaos Emeralds: purple and red
		beq.s	.white
		addq.w	#1,d5
		cmpi.b	#$15,d6
		beq.s	.white
		addq.w	#1,d5
		cmpi.b	#$1E,d6				; Super Emeralds
		beq.s	.white
		addq.w	#1,d5
		cmpi.b	#$21,d6
		bne.s	.done

.white:
		move.b	d5,d6

.done:
		rts
; End of function DCRSDK_AmyEmeraldFlash

; =============== S U B R O U T I N E =======================================
; In Load_Icon_Art. d1 = the zone shown. Z set if it is her finished game's or Metal
; Sonic's, whose card this has loaded. He has another for all the emeralds.

DCRSDK_AmyCard:
		cmpi.w	#AMY_CHARACTER,$34(a0)
		blo.s	.no
		tst.b	$3B(a0)
		beq.s	.no
		cmp.b	$3A(a0),d1
		bne.s	.done
		move.l	a1,-(sp)
		move.l	#Amy_CARD_TILES,d1
		lea	(Amy_CARD_PALETTE).l,a2
		cmpi.w	#AMY_CHARACTER,$34(a0)
		beq.s	.card
		move.l	#Metal_CARD_TILES,d1
		lea	(Metal_CARD_PALETTE).l,a2
		cmpi.b	#2,$3B(a0)
		blo.s	.card
		move.l	#Metal_CARD2_TILES,d1
		lea	(Metal_CARD2_PALETTE).l,a2

.card:
		move.w	#tiles_to_bytes(ArtTile_Save_Misc+$31B),d2
		move.w	#AMY_CARD_TILES_SIZE/2,d3
		move.l	a2,-(sp)
		bsr.w	DCRSDK_AmyDMA
		movea.l	(sp)+,a2
		lea	(Normal_palette_line_4).w,a3
		moveq	#bytesToLcnt($20),d0

.palette:
		move.l	(a2)+,(a3)+
		dbf	d0,.palette
		movea.l	(sp)+,a1
		moveq	#0,d0

.done:
		rts
; ---------------------------------------------------------------------------

.no:
		moveq	#1,d0
		rts
; End of function DCRSDK_AmyCard

Amy_Data:
		binclude "DCRSDK/Amy.unc"
		even
Amy_Data_End:
Metal_Data:
		binclude "DCRSDK/Metal.unc"
		even
Metal_Data_End:
		include "DCRSDK/Amy Data.asm"
		include "DCRSDK/Metal Data.asm"

; The game's own DMAs load these, so neither can cross a 128 KB line
	if MOMPASS>1
	if (Amy_SIGN_ART>>17)<>((Amy_SIGN_ART+AMY_SIGN_ART_SIZE-1)>>17)
		fatal "Amy's signpost art crosses a 128 KB line"
	endif
	if (Amy_SLOT_ART>>17)<>((Amy_SLOT_ART+AMY_SLOT_ART_SIZE-1)>>17)
		fatal "Amy's slot machine art crosses a 128 KB line"
	endif
	if (Metal_SIGN_ART>>17)<>((Metal_SIGN_ART+METAL_SIGN_ART_SIZE-1)>>17)
		fatal "Metal Sonic's signpost art crosses a 128 KB line"
	endif
	if (Metal_SLOT_ART>>17)<>((Metal_SLOT_ART+METAL_SLOT_ART_SIZE-1)>>17)
		fatal "Metal Sonic's slot machine art crosses a 128 KB line"
	endif
	endif
