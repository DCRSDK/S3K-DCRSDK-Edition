; ===========================================================================
; DCRSDK Edition: LEVEL LAYOUTS and LEVEL ORDER
;
; 68000 version of src/dcrsdk_jam_layouts.c. Sonic Jam keeps the layouts in the
; game's own formats, so its rings only need a different address. Its objects are kept as
; what differs from the original's: see 'Jam Objects.asm'.
;
; 'DCRSDK/tools/build_layouts_md.py' makes 'Jam Layouts.asm' and its two .bin files from the
; .lay files, which the C version's pack_jam_layouts.py makes and this build does not use.
; ===========================================================================

; =============== S U B R O U T I N E =======================================
; a1 = the current level's objects (d1 = 0) or rings (d1 = 1) in the chosen layouts,
; when a1 has the original's. With bit 31 set, it is a list of parts. One that is the same as
; the original's has no entry. Keeps all else but d0, d1 and a2.

DCRSDK_LevelLayout:
		tst.w	(Demo_mode_flag).w		; the demos were recorded with the original's
		bne.s	.done
		lea	(Jam_Normal).l,a2
		move.b	(DCRSDK_options+OPT_LEVEL_LAYOUTS).w,d0
		beq.s	.done
		subq.b	#1,d0
		beq.s	.search
		lea	(Jam_Easy).l,a2

.search:
		move.w	d2,-(sp)
		move.w	(Current_zone_and_act).w,d0
		swap	d0
		move.w	d1,d0
		lsl.w	#8,d0				; d0 = the start of the entry
		move.w	(a2)+,d2

.entry:
		cmp.l	(a2),d0
		beq.s	.found
		addq.w	#4+4,a2
		dbf	d2,.entry
		bra.s	.end

.found:
		movea.l	4(a2),a1

.end:
		move.w	(sp)+,d2

.done:
		rts
; End of function DCRSDK_LevelLayout

; =============== S U B R O U T I N E =======================================
; In Load_Level: a0 = a level's layout, packed by DCRSDK/tools/pack_levels.lua to make room
; in the ROM. The rest of the 4 KB is cleared. Trashes d0-d2 and a0-a2.

DCRSDK_UnpackLayout:
		lea	(Level_layout_header).w,a1
		moveq	#0,d0

.next:
		move.b	(a0)+,d0
		beq.s	.end
		bmi.s	.again
		subq.w	#1,d0

.copy:
		move.b	(a0)+,(a1)+
		dbf	d0,.copy
		moveq	#0,d0
		bra.s	.next
; ---------------------------------------------------------------------------

.again:
		move.b	(a0)+,d1			; how far back, from an odd or even address
		lsl.w	#8,d1
		move.b	(a0)+,d1
		movea.l	a1,a2
		suba.w	d1,a2
		subi.w	#$7D+1,d0

.copyback:
		move.b	(a2)+,(a1)+
		dbf	d0,.copyback
		moveq	#0,d0
		bra.s	.next
; ---------------------------------------------------------------------------

.end:
		move.w	#Level_layout_header+$1000,d1
		sub.w	a1,d1
		beq.s	.done
		subq.w	#1,d1

.clear:
		move.b	d0,(a1)+
		dbf	d1,.clear

.done:
		rts
; End of function DCRSDK_UnpackLayout

; =============== S U B R O U T I N E =======================================
; Z clear if the player is going through Sonic Jam's Easy order.

DCRSDK_EasyOrder:
		tst.w	(Competition_mode).w
		bne.s	.no
		tst.w	(Demo_mode_flag).w
		bne.s	.no
		tst.b	(DCRSDK_options+OPT_LEVEL_ORDER).w
		rts

.no:
		moveq	#0,d0
		rts
; End of function DCRSDK_EasyOrder

; =============== S U B R O U T I N E =======================================
; Before a level loads: these zones start at act 2, unless the level select chose
; act 1 or it is only being started again.

DCRSDK_LevelStart:
		move.b	(DCRSDK_level_selected).w,d2
		clr.b	(DCRSDK_level_selected).w
		bsr.s	DCRSDK_EasyOrder
		beq.s	.done
		tst.b	d2
		bne.s	.done
		tst.b	(Respawn_table_keep).w		; back from a bonus stage
		bne.s	.done
		move.w	(Current_zone_and_act).w,d0
		tst.b	d0
		bne.s	.done
		move.w	d0,d1
		ori.w	#$8000,d1
		cmp.w	(DCRSDK_last_zone_and_act).w,d1
		beq.s	.done
		move.w	d0,d1
		lsr.w	#8,d1
		cmpi.w	#$F,d1
		bhi.s	.done
		move.w	#(1<<1)|(1<<2)|(1<<3)|(1<<4)|(1<<5)|(1<<6)|(1<<8)|(1<<$B),d2	; HCZ to LBZ, SOZ and DEZ
		btst	d1,d2
		beq.s	.done
		addq.w	#1,d0
		move.w	d0,(Current_zone_and_act).w
		move.w	d0,(Apparent_zone_and_act).w
		clr.b	(Last_star_post_hit).w

.done:
		rts
; End of function DCRSDK_LevelStart

; =============== S U B R O U T I N E =======================================
; Every frame of a level, before it looks at Restart_level_flag: as Angel Island,
; Mushroom Hill and Lava Reef run on into act 2, go to the next zone instead.

DCRSDK_LevelFrame:
		tst.w	(Restart_level_flag).w		; already leaving
		bne.w	.done
		move.w	(Current_zone_and_act).w,d0
		move.w	(Apparent_zone_and_act).w,d1
		move.w	(DCRSDK_last_zone_and_act).w,d2
		move.w	(DCRSDK_last_apparent).w,d3
		ori.w	#$8000,d0			; so that 0 is the level's first frame
		ori.w	#$8000,d1
		move.w	d0,(DCRSDK_last_zone_and_act).w
		move.w	d1,(DCRSDK_last_apparent).w
		tst.w	d2
		beq.s	.done

		; Angel Island is on act 2's level after the fire, so go by the act shown,
		; which changes at the end sign
		cmpi.w	#$8001,d0
		bne.s	.notaiz
		cmp.w	d0,d1
		bne.s	.done
		cmpi.w	#$8000,d3
		bne.s	.done
		move.w	#$100,d4
		bra.s	.next

.notaiz:
		move.w	#$400,d4
		cmpi.w	#$8701,d0
		beq.s	.moved
		cmpi.w	#$8901,d0
		bne.s	.done
		move.w	#$1600,d4
		cmpi.w	#3,(Player_mode).w
		bne.s	.moved
		addq.w	#1,d4				; Knuckles goes to Hidden Palace

.moved:
		subq.w	#1,d0				; act 1 was the last one, or is the one shown
		cmp.w	d0,d2
		beq.s	.next
		cmp.w	d0,d1
		bne.s	.done

.next:
		bsr.w	DCRSDK_EasyOrder
		beq.s	.done
		move.w	d4,-(sp)
		st	(SRAM_mask_interrupts_flag).w
		jsr	(SaveGame).l			; act 2's results would have done this
		move.w	(sp)+,d4
		move.w	d4,(Current_zone_and_act).w
		move.w	d4,(Apparent_zone_and_act).w
		clr.b	(Last_star_post_hit).w
		clr.b	(Special_bonus_entry_flag).w
		clr.b	(Respawn_table_keep).w
		move.w	#1,(Restart_level_flag).w

.done:
		rts
; End of function DCRSDK_LevelFrame

		even
		include "DCRSDK/Jam Objects.asm"
		include "DCRSDK/Jam Layouts.asm"
Jam_Entries:
		binclude "DCRSDK/Jam Entries.bin"
		even
Jam_Whole:
		binclude "DCRSDK/Jam Whole.bin"
		even
