; ===========================================================================
; DCRSDK Edition: the SOUNDTRACK options, and the All Clear at Launch Base 2's end
;
; 68000 version of src/dcrsdk_soundtrack.c. Nothing in the sound driver changes. Its
; tables of songs are in Z80 RAM, so a song's entry is set there just before the driver
; is asked for that song.
;
; In the ending, the fall back to the planet (Sky Sanctuary's song) and the credits
; (mus_CreditsK, which comes after the sound commands) can have others. Those use song
; $26's entry. The two that loop fade out as the logo comes.
; ===========================================================================

CREDITS_FADE_TIME =	235			; from the last of the text
SONG_MIXED =		0		; Sonic 3's version in its zones, else S&K's

; song, setting, then what to play for each of its values
songchoice macro song,option,first,second,third,fourth
		dc.b song, option
		dc.l first, second, third, fourth
    endm
SONG_CHOICE_SIZE =	2+(4*4)

DCRSDK_Songs:
		songchoice mus_TitleScreen,OPT_MUS_TITLE,Snd_Title,Snd_S3_Title,Snd_Continue,0
		songchoice mus_DataSelect,OPT_MUS_DATA_SELECT,Snd_Menu,Snd_S3_Menu,0,0
		songchoice mus_CompetitionMenu,OPT_MUS_COMPETITION,Snd_2PMenu,Snd_1103_Competition,0,0
		songchoice mus_Continue,OPT_MUS_CONTINUE,Snd_Continue,Snd_S3_Continue,SONG_MIXED,0
		songchoice mus_Knuckles,OPT_MUS_KNUCKLES,Snd_Knux,Snd_S3_Knux,SONG_MIXED,Snd_1103_Knuckles
		songchoice mus_MinibossK,OPT_MUS_MINIBOSS,Snd_Minib_SK,Snd_S3_Minib,SONG_MIXED,0
		songchoice mus_Miniboss,OPT_MUS_MINIBOSS,Snd_Minib_SK,Snd_S3_Minib,SONG_MIXED,0
DCRSDK_SongInvincibility:
		songchoice mus_Invincibility,OPT_MUS_INVINCIBILITY,Snd_Invic,Snd_S3_Invic,SONG_MIXED,Snd_1103_Super	; the 4th only as SUPER THEME's S3 1103
		songchoice mus_ExtraLife,OPT_MUS_1UP,Snd_1UP,Snd_S3_1UP,SONG_MIXED,0
		songchoice mus_CNZ1,OPT_MUS_CNZ,Snd_CNZ1,Snd_1103_CNZ1,0,0
		songchoice mus_CNZ2,OPT_MUS_CNZ,Snd_CNZ2,Snd_1103_CNZ2,0,0
		songchoice mus_FBZ1,OPT_MUS_FBZ1,Snd_FBZ1,Snd_S3_FBZ1,0,0
		songchoice mus_ICZ1,OPT_MUS_ICZ,Snd_ICZ1,Snd_1103_ICZ1,0,0
		songchoice mus_ICZ2,OPT_MUS_ICZ,Snd_ICZ2,Snd_1103_ICZ2,0,0
		songchoice mus_LBZ1,OPT_MUS_LBZ,Snd_LBZ1,Snd_1103_LBZ1,0,0
		songchoice mus_LBZ2,OPT_MUS_LBZ,Snd_LBZ2,Snd_1103_LBZ2,0,0
		songchoice mus_SSZ,OPT_MUS_SSZ,Snd_SSZ,Snd_S3_SSZ,0,0
		dc.w 0

; =============== S U B R O U T I N E =======================================
; In Play_Music, with the Z80 stopped. d0 = the song, which it may change. Keeps
; everything else.

DCRSDK_Soundtrack:
		cmpi.b	#mus_Invincibility,d0
		bne.s	.notsuper
		cmpi.b	#SUPER_THEME_OFF,(DCRSDK_options+OPT_MUS_SUPER).w
		bne.s	.notsuper
		cmpi.b	#$C,(Game_mode).w		; a level
		bne.s	.notsuper
		tst.b	(Super_Sonic_Knux_flag).w
		bne.s	.level
		tst.b	(Super_Tails_flag).w
		beq.s	.notsuper

.level:
		move.b	(Current_music+1).w,d0		; what would be playing without Super

.notsuper:
		cmpi.b	#mus_ExtraLife,d0		; hands back to the song before it
		beq.s	.notlast
		cmpi.b	#mus__End,d0
		blo.s	.last
		cmpi.b	#mus_CreditsK,d0
		blo.s	.notlast			; a monitor's ring or shield sound

.last:
		move.b	d0,(DCRSDK_last_music).w

.notlast:
		cmpi.b	#mus__End,d0
		bhs.w	.command
		movem.l	d1-d3/a0-a1,-(sp)
		clr.w	(DCRSDK_credits_fade).w
		cmpi.b	#mus_SSZ,d0
		beq.w	.ending

.notending:
		cmpi.b	#mus_Credits3,d0		; itself, as in the sound test
		bne.s	.notspare
		move.l	#Snd_S3Credits,d1
		bra.w	.set
; ---------------------------------------------------------------------------

.notspare:
		cmpi.b	#mus_GotThroughAct,d0
		beq.w	.actclear
		cmpi.b	#mus_Ending,d0
		beq.w	.allclear

		lea	DCRSDK_Songs(pc),a0

.find:
		move.b	(a0),d1
		beq.s	.done
		cmp.b	d1,d0
		beq.s	.found
		lea	SONG_CHOICE_SIZE(a0),a0
		bra.s	.find

.found:
		moveq	#0,d2
		move.b	1(a0),d2
		cmpi.b	#mus_Invincibility,d0
		bne.s	.setting
		tst.b	(Super_Sonic_Knux_flag).w	; the same song, but for turning Super
		beq.s	.setting
		moveq	#OPT_MUS_SUPER,d2

.setting:
		lea	(DCRSDK_options).w,a1
		move.b	(a1,d2.w),d2
		cmpi.b	#SUPER_THEME_OFF,d2
		bne.s	.version
		moveq	#0,d2				; in the sound test it still plays

.version:
		lsl.w	#2,d2
		move.l	2(a0,d2.w),d1
		bne.s	.set
		move.l	2(a0),d1
		move.b	(Current_zone).w,d2
		cmpi.b	#6,d2
		bhi.s	.set
		cmpi.b	#4,d2
		beq.s	.set
		move.l	2+4(a0),d1

.set:
		bsr.w	DCRSDK_SetSong

.done:
		movem.l	(sp)+,d1-d3/a0-a1
		rts
; ---------------------------------------------------------------------------

.command:
		cmpi.b	#mus_CreditsK,d0
		beq.s	.credits
		rts
; ---------------------------------------------------------------------------

.credits:
		movem.l	d1-d3/a0-a1,-(sp)
		clr.w	(DCRSDK_credits_fade).w
		moveq	#0,d2
		move.b	(DCRSDK_options+OPT_MUS_CREDITS).w,d2
		beq.s	.done				; S&K
		lsl.w	#2,d2
		move.l	.creditsongs-4(pc,d2.w),d1
		cmpi.l	#Snd_S3Credits,d1
		beq.s	.loops
		cmpi.l	#Snd_1103_Credits,d1
		bne.s	.spare

.loops:
		move.w	#-1,(DCRSDK_credits_fade).w

.spare:
		moveq	#mus_Credits3,d0
		bra.w	.set
; ---------------------------------------------------------------------------
.creditsongs:
		dc.l Snd_S3Credits, Snd_0517_Credits, Snd_0525_Credits, Snd_1103_Credits
; ---------------------------------------------------------------------------

.ending:
		cmpi.b	#$D,(Current_zone).w
		bne.w	.notending
		move.l	#Snd_SSZ,d1			; SSZ, whatever its own line has
		move.b	(DCRSDK_options+OPT_MUS_ENDING).w,d2
		beq.w	.set
		subq.b	#2,d2
		bmi.s	.medley
		move.l	#Snd_S3Credits,d1
		tst.b	d2
		beq.s	.spare
		move.l	#Snd_1103_Credits,d1
		bra.s	.spare
; ---------------------------------------------------------------------------

.medley:
		moveq	#signextendB(mus_CreditsK),d0
		bra.w	.done
; ---------------------------------------------------------------------------
; Launch Base act 2 ends with the All Clear, as in Sonic 3. Its song is the one this
; game's ending has.

.actclear:
		cmpi.w	#$601,(Apparent_zone_and_act).w	; as shown: act 2 is loaded before act 1's tally
		bne.w	.done
		move.b	(DCRSDK_options+OPT_ALL_CLEAR).w,d2
		cmpi.b	#2,d2
		beq.w	.done				; OFF
		moveq	#signextendB(mus_Ending),d0
		tst.b	d2
		bne.s	.allclear			; S3&K
		move.l	#Snd_S3_PresSega,d1
		bra.w	.set

.allclear:
		move.l	#Snd_PresSega,d1
		bra.w	.set
; End of function DCRSDK_Soundtrack

; =============== S U B R O U T I N E =======================================
; Every frame of a level: fades the credits' song when its time comes.

DCRSDK_CreditsFade:
		tst.w	(DCRSDK_credits_fade).w
		ble.s	.done
		subq.w	#1,(DCRSDK_credits_fade).w
		bne.s	.done
		moveq	#signextendB(cmd_FadeOut),d0
		jmp	(Play_Music).l
; ---------------------------------------------------------------------------

.done:
		rts
; End of function DCRSDK_CreditsFade

; =============== S U B R O U T I N E =======================================
; The last of the credits' text has gone.

DCRSDK_CreditsEnd:
		tst.w	(DCRSDK_credits_fade).w
		bpl.s	.done
		move.w	#CREDITS_FADE_TIME,(DCRSDK_credits_fade).w

.done:
		rts
; End of function DCRSDK_CreditsEnd

; =============== S U B R O U T I N E =======================================
; d0 = the credits' scrolling speed, for the S&K medley. The DCRSDK Edition's own lines are
; $2B rows more than the 459, in the same time. And two prototypes' medleys get to their
; game clear at another time, so scroll by as much more or less. The text starts 704
; frames after the music; the game clears 9156, 9501 (0517) and 8953 (0525).

DCRSDK_CreditsScroll:
		tst.b	(DCRSDK_options+OPT_EDITION).w
		beq.s	.original
		movem.l	d1-d4,-(sp)
		move.w	#459+$2B,d1
		move.w	#459,d2
		bsr.s	.scale
		move.b	(DCRSDK_options+OPT_MUS_CREDITS).w,d3
		move.w	#9156-704,d1
		move.w	#9501-704,d2
		subq.b	#2,d3
		beq.s	.another
		move.w	#8953-704,d2
		subq.b	#1,d3
		bne.s	.done

.another:
		bsr.s	.scale

.done:
		movem.l	(sp)+,d1-d4

.original:
		rts
; ---------------------------------------------------------------------------
; d0 = d0*d1/d2, for a d0 below $20000

.scale:
		move.l	d0,d4
		swap	d4
		mulu.w	d1,d4
		mulu.w	d1,d0
		swap	d4
		clr.w	d4
		add.l	d4,d0
		moveq	#0,d4
		swap	d0
		move.w	d0,d4
		divu.w	d2,d4
		move.w	d4,-(sp)			; the result's high word
		swap	d0
		move.w	d0,d4
		divu.w	d2,d4
		move.w	(sp)+,d0
		swap	d0
		move.w	d4,d0
		rts
; End of function DCRSDK_CreditsScroll

; =============== S U B R O U T I N E =======================================
; a1 = the credits' lines: the DCRSDK Edition has its own among the last ones

DCRSDK_CreditsText:
		tst.b	(DCRSDK_options+OPT_EDITION).w
		beq.s	.done
		cmpa.l	#CreditsText_Part2,a1
		bne.s	.done
		lea	(CreditsText_Part2_DCRSDK).l,a1

.done:
		rts
; End of function DCRSDK_CreditsText

; =============== S U B R O U T I N E =======================================
; The two digits in those lines, which the credits' letters do not have, right after them

DCRSDK_CreditsDigits:
		tst.b	(DCRSDK_options+OPT_EDITION).w
		beq.s	.done
		move.l	#ArtUnc_CreditsDigits,d1
		move.w	#tiles_to_bytes(ArtTile_Ending_CreditsText+$41),d2
		move.w	#(ArtUnc_CreditsDigits_End-ArtUnc_CreditsDigits)/2,d3
		jmp	(Add_To_DMA_Queue).l
; ---------------------------------------------------------------------------

.done:
		rts
; End of function DCRSDK_CreditsDigits

; ---------------------------------------------------------------------------
ArtUnc_CreditsDigits:
		dc.l $00000000, $00000000, $00001111, $00011111, $00111100, $00111000, $00111100, $00011111	; 8, top left
		dc.l $00000000, $00000000, $11110000, $11111000, $00111100, $00011100, $00111100, $11111000	; 8, top right
		dc.l $00011111, $01111000, $01110000, $01110000, $01111000, $00111100, $00011111, $00001111	; 8, bottom left
		dc.l $11111000, $00011110, $00001110, $00001110, $00011110, $00111100, $11111000, $11110000	; 8, bottom right
		dc.l $00000000, $00000000, $00000000, $00000000, $00000001, $00000011, $00000111, $00001110	; 4, top left
		dc.l $00000000, $00000000, $01111000, $11111000, $11111000, $10111000, $00111000, $00111000	; 4, top right
		dc.l $00011100, $00111000, $01110000, $11111111, $11111111, $00000000, $00000000, $00000000	; 4, bottom left
		dc.l $00111000, $00111000, $00111000, $11111100, $11111100, $00111000, $00111000, $00111000	; 4, bottom right
ArtUnc_CreditsDigits_End:
	if (ArtUnc_CreditsDigits&$FE0000)<>((ArtUnc_CreditsDigits_End-1)&$FE0000)
		fatal "The credits' digits cross a 128 KB boundary, which a DMA cannot"
	endif

; =============== S U B R O U T I N E =======================================
; Song d0's data is at d1. Trashes d1-d3 and a0-a1.

DCRSDK_SetSong:
		moveq	#0,d2
		move.b	d0,d2
		subq.w	#1,d2
		lea	(Z80_RAM+z80_MusicBanks).l,a0
		adda.w	d2,a0
		lea	(Z80_RAM+z80_MusicPointers).l,a1
		adda.w	d2,a1
		adda.w	d2,a1
		move.b	d1,(a1)+			; low byte first
		move.w	d1,d3
		lsr.w	#8,d3
		ori.b	#$80,d3				; in the Z80's window
		move.b	d3,(a1)
		add.l	d1,d1
		swap	d1
		move.b	d1,(a0)				; the 32 KB bank
		rts
; End of function DCRSDK_SetSong

; =============== S U B R O U T I N E =======================================
; After Launch Base 2's tally: Z clear until the All Clear is over, for 10 seconds at
; most. a0 = the object, whose $2E counts them. A 1-up turns every track back on, and
; one with no data in the ROM's window does not count.

DCRSDK_AllClearPlaying:
		cmpi.b	#2,(DCRSDK_options+OPT_ALL_CLEAR).w
		beq.s	.over
		addq.w	#1,$2E(a0)
		cmpi.w	#10*60,$2E(a0)
		bhs.s	.over
		lea	(Z80_RAM+zTracksStart).l,a1
		moveq	#(zTracksEnd-zTracksStart)/zTrack.len-1,d1
		stopZ80

.track:
		tst.b	(a1)
		bpl.s	.next
		tst.b	zTrack.DataPointerHigh(a1)
		bmi.s	.playing

.next:
		lea	zTrack.len(a1),a1
		dbf	d1,.track
		startZ80

.over:
		moveq	#0,d0
		rts

.playing:
		startZ80
		moveq	#1,d0
		rts
; End of function DCRSDK_AllClearPlaying

; ---------------------------------------------------------------------------
; Sonic 3's versions
; ---------------------------------------------------------------------------
; Two drum samples differ between the games. As with the two cartridges locked on, these
; songs get this game's.
	ifndef dLowerEchoedClapHit_S3
dEchoedClapHit_S3 =		dEchoedClapHit
dLowerEchoedClapHit_S3 =	dLowerEchoedClapHit
	endif

		align $10				; the Death Egg's landing: not a song, but there is room before the next bank
LANDING_BLOCKS =	1600
PCM_LandingSteps:
		binclude "DCRSDK/Landing.pcm"
	if (PCM_LandingSteps&$7FFF)+(LANDING_BLOCKS*16) > $8000
		fatal "Landing.pcm must be within one of the Z80's banks"
	endif
Snd_S3_Bank1:		startBank	; each in a section, as some have the other version's labels
Snd_S3_Title:
		include "Sound/Music/Title (Sonic 3).asm"	; not in one, as Game Complete uses it
Snd_S3_Menu:
	section Sonic3_Menu
		include "Sound/Music/Menu (Sonic 3).asm"
	endsection
Snd_S3_Continue:
	section Sonic3_Continue
		include "Sound/Music/Continue (Sonic 3).asm"
	endsection
Snd_S3_Knux:
	section Sonic3_Knux
		include "Sound/Music/Knuckles (Sonic 3).asm"
	endsection
Snd_S3_Minib:
	section Sonic3_Minib
		include "Sound/Music/Miniboss (Sonic 3).asm"
	endsection
Snd_S3_Invic:
	section Sonic3_Invic
		include "Sound/Music/Invincible (Sonic 3).asm"
	endsection
Snd_S3_1UP:
	section Sonic3_1UP
		include "Sound/Music/1UP (Sonic 3).asm"
	endsection
Snd_S3_FBZ1:
	section Sonic3_FBZ1
		include "Sound/Music/FBZ1 (Sonic 3).asm"
	endsection
Snd_S3_SSZ:
	section Sonic3_SSZ
		include "Sound/Music/SSZ (Sonic 3).asm"
	endsection
Snd_S3_PresSega:
	section Sonic3_PresSega
		include "Sound/Music/Game Complete (Sonic 3).asm"
	endsection
		align $10				; its player counts on this
PCM_SplashSteps:					; not a song, but there is room for it
		binclude "DCRSDK/Splash.pcm"
	finishBank

; ---------------------------------------------------------------------------
; Songs from the Sonic 3 prototype 1103. Their pointers are for one place in a bank
; each, so they are put exactly there. Between them they fit in two banks.
; ---------------------------------------------------------------------------
protosong macro place,file
		org soundBankStart+place-$8000
	binclude file
    endm

Snd_1103_Bank1:		startBank
		protosong $8000,"DCRSDK/Music/s3_1103_cnz1.smps"
		protosong $9BBB,"DCRSDK/Music/s3_1103_cnz2.smps"
		protosong $BB19,"DCRSDK/Music/s3_1103_knuckles.smps"
		protosong $C499,"DCRSDK/Music/s3_1103_icz1.smps"
		protosong $CA37,"DCRSDK/Music/s3_1103_icz2.smps"
		protosong $D04B,"DCRSDK/Music/s3_1103_lbz1.smps"
		protosong $DEAA,"DCRSDK/Music/s3_1103_super.smps"	; its unused song $2E
	finishBank
		even
Snd_1103_CNZ1 =		Snd_1103_Bank1
Snd_1103_CNZ2 =		Snd_1103_Bank1+$1BBB
Snd_1103_Knuckles =	Snd_1103_Bank1+$3B19
Snd_1103_ICZ1 =		Snd_1103_Bank1+$4499
Snd_1103_ICZ2 =		Snd_1103_Bank1+$4A37
Snd_1103_LBZ1 =		Snd_1103_Bank1+$504B
Snd_1103_Super =	Snd_1103_Bank1+$5EAA

; Each bank of songs starts on a 32 KB line: what follows is in the room up to the next
		include "DCRSDK/Level Select.asm"
		include "DCRSDK/Credits Load.asm"
		include "DCRSDK/Title Back.asm"

Snd_1103_Bank2:		startBank
		protosong $8000,"DCRSDK/Music/s3_1103_lbz2.smps"
		protosong $ADCC,"DCRSDK/Music/s3_prototype_ending.smps"
		even
		include "DCRSDK/Credits Screen.asm"		; there is room between these two
		protosong $CCB8,"DCRSDK/Music/s3_1103_competition.smps"
		protosong $E33A,"DCRSDK/Music/s3c_0517_credits.smps"
	finishBank
		even
Snd_1103_LBZ2 =		Snd_1103_Bank2
Snd_1103_Credits =	Snd_1103_Bank2+$2DCC
Snd_0517_Credits =	Snd_1103_Bank2+$633A
Snd_1103_Competition =	Snd_1103_Bank2+$4CB8

Snd_0525_Bank:		startBank
		protosong $84BD,"DCRSDK/Music/sk_0525_credits.smps"
		even
ArtKos_AllEmeralds:
		binclude "DCRSDK/All Emeralds.kos"
		even
ArtKos_Splash:
		binclude "DCRSDK/Splash.kos"
		even
ArtKos_Letters:
		binclude "DCRSDK/All Emeralds Letters.kos"
		protosong $DEAA,"DCRSDK/Music/endless_select.smps"	; the CREDITS screen's
	finishBank
		even
Snd_0525_Credits =	Snd_0525_Bank+$4BD
Snd_EndlessSelect =	Snd_0525_Bank+$5EAA
