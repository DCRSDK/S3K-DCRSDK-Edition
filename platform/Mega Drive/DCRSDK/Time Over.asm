; ===========================================================================
; DCRSDK Edition: TIME OVER on or off
;
; Off, the clock goes on past 9:59 and stops at 99:59, with two digits for the minutes
; and no red flash in the last minute. 68000 version of the same in src/hud.c.
; ===========================================================================

; The HUD's pieces, as Map_HUD's frames 0 and 1, with the time and ring numbers moved right
; to end under the score's. SCORE shows TIME's E, so its own E's tiles ($18) hold the tens
; of minutes. RINGS comes last: the frame without it is the same list, two shorter.
HUD_ALL_PIECES =	12
HUD_NO_RINGS =		2

DCRSDK_NoTimeOverHUD:
		dc.b $80, $D, $20, $00, 0, $00		; SCOR
		dc.b $80, $1, $20, $16, 0, $20		; E
		dc.b $80, $9, $20, $1A, 0, $28		; the score
		dc.b $80, $D, $20, $20, 0, $40
		dc.b $90, $D, $20, $10, 0, $00		; TIME
		dc.b $90, $1, $20, $18, 0, $38		; the time
		dc.b $90, $D, $20, $28, 0, $40
		dc.b $A0, $9, $20, $30, 0, $48		; the rings
		dc.b $40, $5, $01, $0A, 0, $00		; the lives
		dc.b $40, $D, $21, $0E, 0, $10
		dc.b $A0, $D, $20, $08, 0, $00		; RING
		dc.b $A0, $1, $20, $00, 0, $20		; S

; =============== S U B R O U T I N E =======================================
; In Render_HUD: a1 = the frame's pieces and d4 = how many. d4 comes in as its place in
; Map_HUD.

DCRSDK_HUDFrame:
		cmpi.w	#4,d4				; a bonus stage has its own
		bhs.s	.usual
		tst.b	(DCRSDK_options+OPT_NO_TIME_OVER).w
		beq.s	.usual
		tst.w	(Debug_placement_mode).w
		bne.s	.usual
		neg.w	d4				; 0, or 2 with RINGS flashed off
		addi.w	#HUD_ALL_PIECES,d4
		lea	DCRSDK_NoTimeOverHUD(pc),a1
		rts
; ---------------------------------------------------------------------------

.usual:
		lea	(Map_HUD).l,a1
		adda.w	(a1,d4.w),a1
		move.w	(a1)+,d4
		rts
; End of function DCRSDK_HUDFrame
