; ===========================================================================
; DCRSDK Edition: Sonic CD's Spin Dash and Peel Out sounds, in the sound effects' bank
;
; The Mega CD game's FM sounds $9C (the charge), $91 (the launch) and $AB (the charge
; stopped), the same data as in src/dcrsdk_cd_sounds.c. There they play on FM1 and FM2;
; here on FM5 and FM4, as the game's own effects do.
; ===========================================================================

Sound_CDCharge:
	smpsHeaderStartSong 3
	smpsHeaderVoice     Sound_CDDash_RevVoice
	smpsHeaderTempoSFX  $01
	smpsHeaderChanSFX   $01
	smpsHeaderSFXChannel cFM5, Sound_CDCharge_FM5,	$00, $05

; Up a slide, then held until it is stopped
Sound_CDCharge_FM5:
	smpsSetvoice        $00
	dc.b	nRst, $01
	smpsModSet          $01, $01, $09, $FF
	dc.b	$CA, $22
	smpsModOff
	smpsFMAlterVol      $02

Sound_CDCharge_Hold:
	dc.b	smpsNoAttack, $D1, $02
	smpsJump            Sound_CDCharge_Hold

Sound_CDStop:
	smpsHeaderStartSong 3
	smpsHeaderVoice     Sound_CDDash_Voices
	smpsHeaderTempoSFX  $01
	smpsHeaderChanSFX   $01
	smpsHeaderSFXChannel cFM5, Sound_CDStop_FM5,	$00, $00

Sound_CDStop_FM5:
	smpsStop

Sound_CDLaunch:
	smpsHeaderStartSong 3
	smpsHeaderVoice     Sound_CDDash_Voices
	smpsHeaderTempoSFX  $01
	smpsHeaderChanSFX   $02
	smpsHeaderSFXChannel cFM5, Sound_CDLaunch_FM5,	$00, $0A
	smpsHeaderSFXChannel cFM4, Sound_CDLaunch_FM4,	$00, $00

; A low roar
Sound_CDLaunch_FM5:
	smpsSetvoice        $00
	smpsModSet          $01, $01, $20, $08
	dc.b	nRst, $0A

Sound_CDLaunch_Roar:
	dc.b	$88, $0F
	smpsLoop            $00, $03, Sound_CDLaunch_Roar

Sound_CDLaunch_RoarFade:
	dc.b	$88, $0A
	smpsFMAlterVol      $05
	smpsLoop            $00, $06, Sound_CDLaunch_RoarFade
	smpsStop

; The rev dying away
Sound_CDLaunch_FM4:
	smpsSetvoice        $01
	smpsModSet          $01, $01, $C5, $1A
	dc.b	$CD, $07
	smpsChangeTransposition $0C
	smpsFMAlterVol      $09
	smpsSetvoice        $02
	smpsModSet          $03, $01, $09, $FF
	dc.b	$CA, $25
	smpsModSet          $00, $01, $00, $00

Sound_CDLaunch_Fade:
	dc.b	smpsNoAttack
	smpsFMAlterVol      $01
	dc.b	$CB, $02
	smpsLoop            $00, $2A, Sound_CDLaunch_Fade
	smpsStop

; The Death Egg coming down, with LAUNCH BASE ENDING on ORIGINS: the long note, sliding up,
; that Sonic & Knuckles' title song opens with, from its FM5 and FM4 parts
Sound_DeathEggNote:
	smpsHeaderStartSong 3
	smpsHeaderVoice     Sound_DeathEggNote_Voice
	smpsHeaderTempoSFX  $01
	smpsHeaderChanSFX   $03
	smpsHeaderSFXChannel cFM5, Sound_DeathEggNote_FM5, $00, $05
	smpsHeaderSFXChannel cFM4, Sound_DeathEggNote_FM4, $00, $05
	smpsHeaderSFXChannel cPSG3, Sound_DeathEggNote_PSG3, $00, $08

Sound_DeathEggNote_FM5:
	dc.b	$E0, $80			; left
	dc.b	$EF, $00, $F0, $01, $01, $06, $00, $AC, $60, smpsNoAttack, $AC
	smpsStop

Sound_DeathEggNote_FM4:
	dc.b	$E0, $40, $E1, $FC		; right, a little lower
	dc.b	$EF, $00, $F0, $01, $01, $06, $00, $AC, $60, smpsNoAttack, $AC
	smpsStop

Sound_DeathEggNote_PSG3:				; the wind
	smpsPSGform $E4
	dc.b	nMaxPSG, $60, smpsNoAttack, nMaxPSG
	smpsStop

Sound_DeathEggNote_Voice:
	dc.b	$3D, $51, $21, $30, $10, $1F, $1F, $1F, $1F, $0F, $00, $00, $00
	dc.b	$00, $00, $00, $00, $1F, $4F, $4F, $4F, $10, $8E, $8E, $8E

; As the chip takes them
Sound_CDDash_Voices:
	dc.b	$FA, $21, $30, $10, $32, $1F, $1F, $1F, $1F, $05, $18, $09, $02
	dc.b	$06, $0F, $06, $02, $1F, $2F, $4F, $2F, $0F, $1A, $0E, $80
	dc.b	$FD, $09, $03, $00, $00, $1F, $1F, $1F, $1F, $10, $0C, $0C, $0C
	dc.b	$0B, $1F, $10, $05, $1F, $2F, $4F, $2F, $09, $80, $8E, $88
Sound_CDDash_RevVoice:
	dc.b	$3C, $00, $44, $02, $02, $1F, $1F, $1F, $15, $00, $1F, $00, $00
	dc.b	$00, $00, $00, $00, $0F, $0F, $0F, $0F, $0D, $80, $28, $80
