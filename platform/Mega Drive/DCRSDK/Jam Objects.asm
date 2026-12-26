; ===========================================================================
; DCRSDK Edition: the object manager for Sonic Jam's layouts
;
; They have many of the original game's objects, in the same order, so a layout is not kept
; whole. It is a list of parts, each a run of entries in an original layout or in Jam_Entries:
; a byte for how many, and 3 for where. That is a tenth of the room. The part before a list's
; first is one end marker, which stops a search backwards.
;
; It does what Load_Sprites and Seek_Object_Manager do, in the same order. Those still load
; the original layouts. Object_load_addr_front and _back hold, in place of an address, a
; part's offset from Jam_Parts and the number of the entry in it.
;
; While it runs: a0 = entry, a2 = its part, d5 = its number in it, a3 = its respawn byte
; ===========================================================================

DCRSDK_JAM_ROUTINE =	$10		; Object_load_routine while a list of parts is in use

; =============== S U B R O U T I N E =======================================
; From Load_Sprites as a level loads: a1 = its list, with bit 31 set.

DCRSDK_JamStart:
		move.b	#DCRSDK_JAM_ROUTINE,(Object_load_routine).w
		move.l	a1,d7
		andi.l	#$FFFFFF,d7
		movea.l	d7,a2
		moveq	#0,d5
		lea	(Object_respawn_table).w,a3
		bsr.w	JamObj_Entry
		bsr.w	JamObj_Save
		move.l	d7,(Object_load_addr_back).w
		move.w	(Camera_X_pos).w,d6
		subi.w	#$80,d6
		bcc.s	.positive
		moveq	#0,d6

.positive:
		andi.w	#$FF80,d6
		bsr.w	JamObj_Forward
		bsr.w	JamObj_SaveFront
		lea	(Object_respawn_table).w,a3
		move.l	(Object_load_addr_back).w,d5
		bsr.w	JamObj_Load
		subi.w	#$80,d6
		bcs.s	.back
		bsr.w	JamObj_Forward

.back:
		bsr.w	JamObj_SaveBack
		move.w	#-1,(Camera_X_pos_coarse).w
		move.w	(Camera_Y_pos).w,d0
		andi.w	#$FF80,d0
		move.w	d0,(Camera_Y_pos_coarse).w

; =============== S U B R O U T I N E =======================================
; Every frame after that.

DCRSDK_JamObjects:
		move.w	(Camera_Y_pos).w,d1
		subi.w	#$80,d1
		andi.w	#$FF80,d1
		move.w	d1,(Camera_Y_pos_coarse_back).w
		move.w	(Camera_X_pos).w,d1
		subi.w	#$80,d1
		andi.w	#$FF80,d1
		move.w	d1,(Camera_X_pos_coarse_back).w
		movea.l	(Object_index_addr).w,a4
		move.w	(Camera_Y_pos).w,d3
		andi.w	#$FF80,d3
		move.w	d3,d4
		addi.w	#$200,d4
		tst.w	(Camera_min_Y_pos).w
		bpl.s	.nowrap
		lea	JamObj_CheckWrap(pc),a6
		subi.w	#$80,d3
		bpl.s	.top
		and.w	(Screen_Y_wrap_value).w,d3
		bra.s	.ready
; ---------------------------------------------------------------------------

.top:
		move.w	(Screen_Y_wrap_value).w,d0
		addq.w	#1,d0
		cmp.w	d0,d4
		bls.s	.check
		and.w	(Screen_Y_wrap_value).w,d4
		bra.s	.ready
; ---------------------------------------------------------------------------

.nowrap:
		subi.w	#$80,d3
		bpl.s	.check
		moveq	#0,d3

.check:
		lea	JamObj_Check(pc),a6

.ready:
		move.w	(Camera_X_pos).w,d6
		andi.w	#$FF80,d6
		cmp.w	(Camera_X_pos_coarse).w,d6
		beq.w	.vertical
		bge.s	.right

; Left: load what comes in there, and let go of what went out on the right
		move.w	d6,(Camera_X_pos_coarse).w
		bsr.w	JamObj_LoadBack
		subi.w	#$80,d6
		bcs.s	.leftdone
		jsr	(AllocateObject).l
		bne.s	.leftdone

.left:
		bsr.w	JamObj_Previous
		cmp.w	(a0),d6
		bge.s	.leftend
		jsr	(a6)
		beq.s	.left
		bsr.w	JamObj_Next			; no slot is left: the original goes one too far here
		subq.w	#1,a3

.leftend:
		bsr.w	JamObj_Next

.leftdone:
		bsr.w	JamObj_SaveBack
		bsr.w	JamObj_FrontLeft
		bra.s	.vertical
; ---------------------------------------------------------------------------

.right:
		move.w	d6,(Camera_X_pos_coarse).w
		bsr.w	JamObj_LoadFront
		addi.w	#$280,d6
		jsr	(AllocateObject).l
		bne.s	.rightdone

.nextright:
		cmp.w	(a0),d6
		bls.s	.rightdone
		jsr	(a6)
		bne.s	.rightend
		bsr.w	JamObj_Next
		bra.s	.nextright
; ---------------------------------------------------------------------------

.rightend:
		bsr.w	JamObj_Next

.rightdone:
		bsr.w	JamObj_SaveFront
		bsr.w	JamObj_BackRight

; Up or down: load what is in the row that comes in
.vertical:
		move.w	(Camera_Y_pos).w,d6
		andi.w	#$FF80,d6
		move.w	d6,d3
		cmp.w	(Camera_Y_pos_coarse).w,d6
		beq.w	.done
		bge.s	.down
		tst.w	(Camera_min_Y_pos).w
		bpl.s	.up
		tst.w	d6
		bne.s	.upwrap
		cmpi.w	#$80,(Camera_Y_pos_coarse).w
		bne.s	.downwrap

.upwrap:
		subi.w	#$80,d3
		bpl.s	.row
		and.w	(Screen_Y_wrap_value).w,d3
		bra.s	.row
; ---------------------------------------------------------------------------

.up:
		subi.w	#$80,d3
		bmi.s	.done
		bra.s	.row
; ---------------------------------------------------------------------------

.down:
		tst.w	(Camera_min_Y_pos).w
		bpl.s	.downnowrap
		tst.w	(Camera_Y_pos_coarse).w
		bne.s	.downwrap
		cmpi.w	#$80,d6
		bne.s	.upwrap

.downwrap:
		addi.w	#$180,d3
		cmp.w	(Screen_Y_wrap_value).w,d3
		blo.s	.row
		and.w	(Screen_Y_wrap_value).w,d3
		bra.s	.row
; ---------------------------------------------------------------------------

.downnowrap:
		addi.w	#$180,d3
		cmp.w	(Screen_Y_wrap_value).w,d3
		bhi.s	.done

.row:
		jsr	(AllocateObject).l
		bne.s	.done
		move.w	d3,d4
		addi.w	#$80,d4
		bsr.w	JamObj_LoadFront
		movea.l	a2,a5				; the part to stop in
		bsr.w	JamObj_LoadBack

.object:
		cmpa.l	a2,a5
		bne.s	.inside
		cmp.w	(Object_load_addr_front+2).w,d5
		beq.s	.done

.inside:
		tst.b	(a3)
		bmi.s	.next
		move.w	2(a0),d1
		move.w	d1,d2
		andi.w	#$FFF,d1
		cmp.w	d3,d1
		blo.s	.next
		cmp.w	d4,d1
		bhi.s	.next
		bsr.s	JamObj_Create
		bne.s	.done

.next:
		bsr.w	JamObj_Next
		bra.s	.object
; ---------------------------------------------------------------------------

.done:
		move.w	d6,(Camera_Y_pos_coarse).w
		rts
; End of function DCRSDK_JamObjects

; =============== S U B R O U T I N E =======================================
; Makes the object if it is in range and not already there. a1 = a free slot, d0 = how many
; are after it. Z clear if that was the last free one.

JamObj_CheckWrap:				; the range goes round the bottom of the level
		tst.b	(a3)
		bmi.s	JamObj_No
		move.w	2(a0),d1
		move.w	d1,d2
		andi.w	#$FFF,d1
		tst.w	d2
		bmi.s	JamObj_Create			; it is loaded at any height
		cmp.w	d3,d1
		bhs.s	JamObj_Create
		cmp.w	d4,d1
		bls.s	JamObj_Create

JamObj_No:
		moveq	#0,d1
		rts
; ---------------------------------------------------------------------------

JamObj_Check:
		tst.b	(a3)
		bmi.s	JamObj_No
		move.w	2(a0),d1
		move.w	d1,d2
		andi.w	#$FFF,d1
		tst.w	d2
		bmi.s	JamObj_Create
		cmp.w	d3,d1
		blo.s	JamObj_No
		cmp.w	d4,d1
		bhi.s	JamObj_No

JamObj_Create:					; d1 = its Y position, d2 = that with its flags
		bset	#7,(a3)
		move.w	(a0),x_pos(a1)
		move.w	d1,y_pos(a1)
		rol.w	#3,d2
		andi.w	#3,d2
		move.b	d2,render_flags(a1)
		move.b	d2,status(a1)
		move.b	4(a0),d2
		add.w	d2,d2
		add.w	d2,d2
		move.l	(a4,d2.w),(a1)
		move.b	5(a0),subtype(a1)
		move.w	a3,respawn_addr(a1)
		jmp	(CreateNewSprite4).l
; End of function JamObj_CheckWrap

; =============== S U B R O U T I N E =======================================
; Seek_Object_Manager, for these.

DCRSDK_JamSeek:
		move.w	(Camera_X_pos).w,d6
		addi.w	#$400,d6
		andi.w	#$FF80,d6
		cmp.w	(Camera_X_pos_coarse).w,d6
		beq.s	.done
		bge.s	.right
		move.w	d6,(Camera_X_pos_coarse).w
		bsr.s	JamObj_LoadBack
		subi.w	#$80,d6
		bcs.s	.leftdone

.left:
		bsr.s	JamObj_Previous
		cmp.w	(a0),d6
		blt.s	.left
		bsr.s	JamObj_Next

.leftdone:
		bsr.w	JamObj_SaveBack
		bra.s	JamObj_FrontLeft
; ---------------------------------------------------------------------------

.right:
		move.w	d6,(Camera_X_pos_coarse).w
		bsr.s	JamObj_LoadFront
		addi.w	#$280,d6
		bsr.s	JamObj_Forward
		bsr.s	JamObj_SaveFront
		bra.s	JamObj_BackRight
; ---------------------------------------------------------------------------

.done:
		rts
; End of function DCRSDK_JamSeek

; =============== S U B R O U T I N E =======================================
; The view went left: move the front back with it.

JamObj_FrontLeft:
		bsr.s	JamObj_LoadFront
		addi.w	#$300,d6

.next:
		bsr.s	JamObj_Previous
		cmp.w	(a0),d6
		ble.s	.next
		bsr.s	JamObj_Next
		bra.s	JamObj_SaveFront
; End of function JamObj_FrontLeft

; =============== S U B R O U T I N E =======================================
; The view went right: move the back on with it.

JamObj_BackRight:
		bsr.s	JamObj_LoadBack
		subi.w	#$300,d6
		bcs.s	JamObj_SaveBack
		bsr.s	JamObj_Forward
		bra.s	JamObj_SaveBack
; End of function JamObj_BackRight

; =============== S U B R O U T I N E =======================================
; On to the first entry that is at or past d6.

JamObj_Forward:
		cmp.w	(a0),d6
		bls.s	JamObj_SamePart
		bsr.s	JamObj_Next
		bra.s	JamObj_Forward
; End of function JamObj_Forward

; =============== S U B R O U T I N E =======================================

JamObj_Next:
		addq.w	#1,a3
		addq.w	#6,a0
		addq.w	#1,d5
		cmp.b	(a2),d5
		bne.s	JamObj_SamePart
		addq.w	#4,a2
		moveq	#0,d5
		bra.s	JamObj_Entry
; ---------------------------------------------------------------------------

JamObj_Previous:
		subq.w	#1,a3
		subq.w	#6,a0
		subq.w	#1,d5
		bpl.s	JamObj_SamePart
		subq.w	#4,a2
		moveq	#0,d5
		move.b	(a2),d5
		subq.w	#1,d5
		bra.s	JamObj_Entry
; ---------------------------------------------------------------------------

JamObj_LoadFront:
		movea.w	(Object_respawn_index_front).w,a3
		move.l	(Object_load_addr_front).w,d5
		bra.s	JamObj_Load
; ---------------------------------------------------------------------------

JamObj_LoadBack:
		movea.w	(Object_respawn_index_back).w,a3
		move.l	(Object_load_addr_back).w,d5

JamObj_Load:
		lea	(Jam_Parts).l,a2
		swap	d5
		adda.w	d5,a2
		swap	d5

JamObj_Entry:					; a0 = entry d5 of the part at a2
		move.l	(a2),d7
		andi.l	#$FFFFFF,d7
		movea.l	d7,a0
		move.w	d5,d7
		add.w	d7,d7
		adda.w	d7,a0
		add.w	d7,d7
		adda.w	d7,a0

JamObj_SamePart:
		rts
; ---------------------------------------------------------------------------

JamObj_SaveFront:
		bsr.s	JamObj_Save
		move.l	d7,(Object_load_addr_front).w
		move.w	a3,(Object_respawn_index_front).w
		rts
; ---------------------------------------------------------------------------

JamObj_SaveBack:
		bsr.s	JamObj_Save
		move.l	d7,(Object_load_addr_back).w
		move.w	a3,(Object_respawn_index_back).w
		rts
; ---------------------------------------------------------------------------

JamObj_Save:
		move.l	a2,d7
		subi.l	#Jam_Parts,d7
		swap	d7
		move.w	d5,d7
		rts
; End of function JamObj_Next
