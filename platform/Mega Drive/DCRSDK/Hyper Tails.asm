; ===========================================================================
; DCRSDK Edition: Hyper Tails
;
; 68000 version of src/dcrsdk_super_hyper_tails.c. With the SUPER AND HYPER TAILS
; option, seven Chaos Emeralds make Tails Super and the Super Emeralds make him
; Hyper: the original's Super Tails, with the Flickies, and an afterimage like Hyper
; Sonic's. Without it he only has the original form. The tests for the emeralds are
; in Tails_Test_For_Flight and Tails_Transform.
;
; The afterimage is two objects, one for Tails and one for his tails.
; ===========================================================================

; =============== S U B R O U T I N E =======================================
; Tails has just transformed with the Super Emeralds.

DCRSDK_HyperTails:
		jsr	(DCRSDK_TailsTwoForms).l
		beq.s	.done
		st	(Super_Tails_flag).w		; as Hyper Sonic's is
		lea	(Super_stars).w,a1
		bsr.s	.trail
		move.w	#Player_1,parent(a1)
		lea	(Shield_P2).w,a1		; free while Tails is alone
		bsr.s	.trail
		move.w	#Tails_tails,parent(a1)

.done:
		rts
; ---------------------------------------------------------------------------

.trail:
		movea.l	a1,a2
		moveq	#0,d1
		moveq	#bytesToWcnt(object_size),d2

.clear:
		move.w	d1,(a2)+
		dbf	d2,.clear
		move.l	#Obj_HyperTailsTrail,(a1)
		move.b	#$18,width_pixels(a1)
		move.b	#$18,height_pixels(a1)
		rts
; End of function DCRSDK_HyperTails

; ---------------------------------------------------------------------------
; Its parent as it is now, where Tails was 3 or 5 position table entries ago

Obj_HyperTailsTrail:
		cmpi.b	#-1,(Super_Tails_flag).w
		bne.s	.delete
		moveq	#$C,d1
		btst	#0,(Level_frame_counter+1).w
		beq.s	.even
		moveq	#$14,d1

.even:
		move.w	(Pos_table_index).w,d0
		sub.b	d1,d0
		lea	(Pos_table).w,a1
		adda.w	d0,a1
		move.w	(a1)+,x_pos(a0)
		move.w	(a1),y_pos(a0)
		movea.w	parent(a0),a1
		move.l	mappings(a1),mappings(a0)
		move.w	art_tile(a1),art_tile(a0)
		move.w	priority(a1),priority(a0)
		move.b	mapping_frame(a1),mapping_frame(a0)
		move.b	render_flags(a1),render_flags(a0)
		jmp	(Draw_Sprite).l
; ---------------------------------------------------------------------------

.delete:
		jmp	(Delete_Current_Sprite).l
