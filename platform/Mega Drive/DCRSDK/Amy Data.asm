; Made by tools/build_amy_md.py. Art: the S2A "Origins Amy" mod

Amy_MAP =	Amy_Data+$0
Amy_PEEL_MAP =	Amy_Data+$1F6
Amy_HAMMER_MAP =	Amy_Data+$216
Amy_IDLE_MAP =	Amy_Data+$232
Amy_LIFE_NEM =	Amy_Data+$41A0
Amy_DS_FRAME =	Amy_Data+$43BC
Amy_DS_TILES =	Amy_Data+$43F4
Amy_DS_LIVES =	Amy_Data+$4814
Amy_WATER =	Amy_Data+$4832
Amy_RESULTS_KOSM =	Amy_Data+$488C
Amy_SIGN_ART =	Amy_Data+$4B20
Amy_SLOT_ART =	Amy_Data+$4E20
Amy_CARD_TILES =	Amy_Data+$5020
Amy_CARD_PALETTE =	Amy_Data+$58E0
Amy_BS_MAP =	Amy_Data+$5900
Amy_BS_PALETTE =	Amy_Data+$5ABC
Amy_SSR_ICON =	Amy_Data+$5ADC
Amy_CONTINUE_ICONS =	Amy_Data+$5BFC
Amy_SB_MAP =	Amy_Data+$5D3C
Amy_DDZ_MAP =	Amy_Data+$5FF8
Amy_POSE_MAP =	Amy_Data+$63A4
Amy_POSE_KOSM =	Amy_Data+$64AE
Amy_POSE_PALETTE =	Amy_Data+$7832
Amy_POSE_SUPER_PALETTE =	Amy_Data+$7852
Amy_LOGO_MAP =	Amy_Data+$7872
Amy_END_STAND =	Amy_Data+$7910
Amy_END_RIDERS =	Amy_Data+$79D0
AMY_BS_MAP_SIZE =	444
AMY_BS_PALETTE_SIZE =	32
AMY_CARD_PALETTE_SIZE =	32
AMY_CARD_TILES_SIZE =	2240
AMY_CONTINUE_ICONS_SIZE =	320
AMY_DDZ_MAP_SIZE =	940
AMY_DS_FRAME_SIZE =	56
AMY_DS_LIVES_SIZE =	30
AMY_DS_TILES_SIZE =	1056
AMY_END_RIDERS_SIZE =	24
AMY_END_STAND_SIZE =	192
AMY_LIFE_NEM_SIZE =	539
AMY_LOGO_MAP_SIZE =	158
AMY_POSE_KOSM_SIZE =	4995
AMY_POSE_MAP_SIZE =	266
AMY_POSE_PALETTE_SIZE =	32
AMY_POSE_SUPER_PALETTE_SIZE =	32
AMY_RESULTS_KOSM_SIZE =	659
AMY_SB_MAP_SIZE =	700
AMY_SIGN_ART_SIZE =	768
AMY_SLOT_ART_SIZE =	512
AMY_SSR_ICON_SIZE =	288
AMY_WATER_SIZE =	90

Amy_Art:		; where each frame's tiles are, and how many words; or its list, and $8000 + how many more
		dc.l Amy_Data
		dc.w 0
		dc.l Amy_Runs0
		dc.w $8000+3
		dc.l Amy_Data+$15968
		dc.w 240
		dc.l Amy_Data+$1FD68
		dc.w 240
		dc.l Amy_Data+$1FF48
		dc.w 240
		dc.l Amy_Runs1
		dc.w $8000+1
		dc.l Amy_Runs2
		dc.w $8000+3
		dc.l Amy_Data+$1ABA8
		dc.w 240
		dc.l Amy_Runs3
		dc.w $8000+1
		dc.l Amy_Data+$B328
		dc.w 304
		dc.l Amy_Runs4
		dc.w $8000+1
		dc.l Amy_Data+$C4C8
		dc.w 224
		dc.l Amy_Data+$E148
		dc.w 256
		dc.l Amy_Data+$B728
		dc.w 256
		dc.l Amy_Runs5
		dc.w $8000+1
		dc.l Amy_Runs6
		dc.w $8000+1
		dc.l Amy_Data+$DC68
		dc.w 272
		dc.l Amy_Runs7
		dc.w $8000+1
		dc.l Amy_Data+$260C8
		dc.w 240
		dc.l Amy_Data+$26668
		dc.w 224
		dc.l Amy_Data+$26488
		dc.w 240
		dc.l Amy_Data+$173A8
		dc.w 224
		dc.l Amy_Data+$262A8
		dc.w 240
		dc.l Amy_Data+$24648
		dc.w 208
		dc.l Amy_Data+$24468
		dc.w 240
		dc.l Amy_Data+$1BCC8
		dc.w 288
		dc.l Amy_Runs8
		dc.w $8000+1
		dc.l Amy_Data+$7EA8
		dc.w 224
		dc.l Amy_Data+$C028
		dc.w 256
		dc.l Amy_Data+$9A08
		dc.w 256
		dc.l Amy_Runs9
		dc.w $8000+3
		dc.l Amy_Runs10
		dc.w $8000+1
		dc.l Amy_Data+$BE08
		dc.w 272
		dc.l Amy_Runs11
		dc.w $8000+3
		dc.l Amy_Runs12
		dc.w $8000+3
		dc.l Amy_Data+$161A8
		dc.w 240
		dc.l Amy_Data+$10EC8
		dc.w 256
		dc.l Amy_Runs13
		dc.w $8000+1
		dc.l Amy_Data+$BAE8
		dc.w 256
		dc.l Amy_Data+$A028
		dc.w 256
		dc.l Amy_Runs14
		dc.w $8000+3
		dc.l Amy_Runs15
		dc.w $8000+2
		dc.l Amy_Runs16
		dc.w $8000+2
		dc.l Amy_Runs17
		dc.w $8000+3
		dc.l Amy_Data+$24188
		dc.w 240
		dc.l Amy_Runs18
		dc.w $8000+3
		dc.l Amy_Runs19
		dc.w $8000+1
		dc.l Amy_Data+$E848
		dc.w 272
		dc.l Amy_Data+$EBE8
		dc.w 272
		dc.l Amy_Data+$1BAE8
		dc.w 240
		dc.l Amy_Data+$13E08
		dc.w 224
		dc.l Amy_Runs20
		dc.w $8000+1
		dc.l Amy_Runs21
		dc.w $8000+2
		dc.l Amy_Data+$9848
		dc.w 224
		dc.l Amy_Data+$1D888
		dc.w 208
		dc.l Amy_Runs22
		dc.w $8000+2
		dc.l Amy_Data+$20B88
		dc.w 192
		dc.l Amy_Data+$229C8
		dc.w 176
		dc.l Amy_Data+$B008
		dc.w 192
		dc.l Amy_Data+$22828
		dc.w 208
		dc.l Amy_Data+$213A8
		dc.w 240
		dc.l Amy_Data+$1BAE8
		dc.w 240
		dc.l Amy_Runs23
		dc.w $8000+2
		dc.l Amy_Runs20
		dc.w $8000+1
		dc.l Amy_Data+$8FA8
		dc.w 224
		dc.l Amy_Data+$9848
		dc.w 224
		dc.l Amy_Data+$1D888
		dc.w 208
		dc.l Amy_Data+$220A8
		dc.w 272
		dc.l Amy_Data+$20B88
		dc.w 192
		dc.l Amy_Data+$229C8
		dc.w 176
		dc.l Amy_Data+$B008
		dc.w 192
		dc.l Amy_Data+$22828
		dc.w 208
		dc.l Amy_Runs24
		dc.w $8000+2
		dc.l Amy_Data+$E608
		dc.w 288
		dc.l Amy_Data+$1C5E8
		dc.w 224
		dc.l Amy_Data+$8468
		dc.w 208
		dc.l Amy_Data+$16708
		dc.w 192
		dc.l Amy_Data+$18328
		dc.w 176
		dc.l Amy_Data+$10D28
		dc.w 208
		dc.l Amy_Data+$16888
		dc.w 256
		dc.l Amy_Data+$8608
		dc.w 288
		dc.l Amy_Data+$1D368
		dc.w 224
		dc.l Amy_Data+$D348
		dc.w 144
		dc.l Amy_Data+$117C8
		dc.w 192
		dc.l Amy_Runs25
		dc.w $8000+1
		dc.l Amy_Runs26
		dc.w $8000+1
		dc.l Amy_Runs27
		dc.w $8000+3
		dc.l Amy_Runs28
		dc.w $8000+1
		dc.l Amy_Data+$16DC8
		dc.w 240
		dc.l Amy_Runs29
		dc.w $8000+1
		dc.l Amy_Data+$22CC8
		dc.w 208
		dc.l Amy_Runs30
		dc.w $8000+3
		dc.l Amy_Data+$24B88
		dc.w 272
		dc.l Amy_Data+$230C8
		dc.w 192
		dc.l Amy_Data+$101C8
		dc.w 240
		dc.l Amy_Data+$103A8
		dc.w 288
		dc.l Amy_Data+$10BA8
		dc.w 192
		dc.l Amy_Runs31
		dc.w $8000+1
		dc.l Amy_Data+$1EDC8
		dc.w 272
		dc.l Amy_Data+$25428
		dc.w 272
		dc.l Amy_Data+$1C0E8
		dc.w 192
		dc.l Amy_Runs32
		dc.w $8000+1
		dc.l Amy_Data+$20D08
		dc.w 288
		dc.l Amy_Data+$21108
		dc.w 192
		dc.l Amy_Data+$FDC8
		dc.w 240
		dc.l Amy_Data+$224A8
		dc.w 208
		dc.l Amy_Data+$14808
		dc.w 208
		dc.l Amy_Data+$C848
		dc.w 192
		dc.l Amy_Runs33
		dc.w $8000+1
		dc.l Amy_Data+$10788
		dc.w 256
		dc.l Amy_Data+$273A8
		dc.w 176
		dc.l Amy_Data+$AEA8
		dc.w 176
		dc.l Amy_Data+$1DF48
		dc.w 160
		dc.l Amy_Data+$15CA8
		dc.w 192
		dc.l Amy_Data+$235E8
		dc.w 240
		dc.l Amy_Data+$171E8
		dc.w 224
		dc.l Amy_Runs34
		dc.w $8000+1
		dc.l Amy_Data+$1E088
		dc.w 176
		dc.l Amy_Data+$139A8
		dc.w 192
		dc.l Amy_Data+$1D228
		dc.w 160
		dc.l Amy_Data+$19DE8
		dc.w 272
		dc.l Amy_Data+$1B868
		dc.w 320
		dc.l Amy_Data+$13788
		dc.w 272
		dc.l Amy_Data+$9D88
		dc.w 336
		dc.l Amy_Data+$164C8
		dc.w 288
		dc.l Amy_Data+$21E48
		dc.w 304
		dc.l Amy_Data+$D128
		dc.w 272
		dc.l Amy_Data+$DE88
		dc.w 352
		dc.l Amy_Data+$1BF08
		dc.w 240
		dc.l Amy_Data+$11B08
		dc.w 256
		dc.l Amy_Runs35
		dc.w $8000+3
		dc.l Amy_Data+$26CE8
		dc.w 256
		dc.l Amy_Data+$11D08
		dc.w 256
		dc.l Amy_Runs36
		dc.w $8000+3
		dc.l Amy_Data+$B188
		dc.w 208
		dc.l Amy_Runs37
		dc.w $8000+3
		dc.l Amy_Data+$D468
		dc.w 208
		dc.l Amy_Runs38
		dc.w $8000+3
		dc.l Amy_Runs39
		dc.w $8000+3
		dc.l Amy_Runs40
		dc.w $8000+3
		dc.l Amy_Data+$11F08
		dc.w 224
		dc.l Amy_Runs41
		dc.w $8000+1
		dc.l Amy_Runs42
		dc.w $8000+3
		dc.l Amy_Runs43
		dc.w $8000+1
		dc.l Amy_Runs44
		dc.w $8000+2
		dc.l Amy_Runs45
		dc.w $8000+3
		dc.l Amy_Data+$20828
		dc.w 240
		dc.l Amy_Runs46
		dc.w $8000+2
		dc.l Amy_Data+$25428
		dc.w 272
		dc.l Amy_Data+$251C8
		dc.w 304
		dc.l Amy_Data+$17B88
		dc.w 176
		dc.l Amy_Data+$1CF28
		dc.w 160
		dc.l Amy_Data+$149A8
		dc.w 176
		dc.l Amy_Data+$1B4A8
		dc.w 160
		dc.l Amy_Data+$131E8
		dc.w 160
		dc.l Amy_Runs47
		dc.w $8000+1
		dc.l Amy_Data+$1FC08
		dc.w 176
		dc.l Amy_Data+$18928
		dc.w 240
		dc.l Amy_Runs48
		dc.w $8000+3
		dc.l Amy_Data+$1D528
		dc.w 208
		dc.l Amy_Data+$157E8
		dc.w 192
		dc.l Amy_Data+$15E28
		dc.w 224
		dc.l Amy_Data+$15448
		dc.w 240
		dc.l Amy_Data+$14648
		dc.w 224
		dc.l Amy_Data+$8BC8
		dc.w 288
		dc.l Amy_Runs49
		dc.w $8000+2
		dc.l Amy_Data+$10988
		dc.w 272
		dc.l Amy_Data+$142E8
		dc.w 272
		dc.l Amy_Data+$15068
		dc.w 272
		dc.l Amy_Data+$13568
		dc.w 272
		dc.l Amy_Data+$18008
		dc.w 224
		dc.l Amy_Data+$1E908
		dc.w 224
		dc.l Amy_Data+$11408
		dc.w 224
		dc.l Amy_Runs50
		dc.w $8000+1
		dc.l Amy_Data+$1A508
		dc.w 240
		dc.l Amy_Runs50
		dc.w $8000+1
		dc.l Amy_Runs51
		dc.w $8000+2
		dc.l Amy_Runs52
		dc.w $8000+1
		dc.l Amy_Runs53
		dc.w $8000+1
		dc.l Amy_Runs54
		dc.w $8000+3
		dc.l Amy_Data+$26EE8
		dc.w 224
		dc.l Amy_Data+$23248
		dc.w 224
		dc.l Amy_Data+$1A008
		dc.w 240
		dc.l Amy_Data+$215A8
		dc.w 224
		dc.l Amy_Runs55
		dc.w $8000+3
		dc.l Amy_Runs56
		dc.w $8000+2
		dc.l Amy_Runs27
		dc.w $8000+3
		dc.l Amy_Runs57
		dc.w $8000+2
		dc.l Amy_Runs50
		dc.w $8000+1
		dc.l Amy_Data+$1A508
		dc.w 240
		dc.l Amy_Runs50
		dc.w $8000+1
		dc.l Amy_Data+$18C48
		dc.w 240
		dc.l Amy_Data+$1EAC8
		dc.w 224
		dc.l Amy_Runs58
		dc.w $8000+3
		dc.l Amy_Runs59
		dc.w $8000+3
		dc.l Amy_Data+$11228
		dc.w 240
		dc.l Amy_Data+$D9A8
		dc.w 224
		dc.l Amy_Data+$1AD88
		dc.w 224
		dc.l Amy_Data+$16A88
		dc.w 240
		dc.l Amy_Data+$22CC8
		dc.w 208
		dc.l Amy_Data+$FC28
		dc.w 208
		dc.l Amy_Data+$C9C8
		dc.w 192
		dc.l Amy_Runs60
		dc.w $8000+2
		dc.l Amy_Data+$1CDA8
		dc.w 192
		dc.l Amy_Runs61
		dc.w $8000+1
		dc.l Amy_Data+$1E7A8
		dc.w 176
		dc.l Amy_Runs62
		dc.w $8000+1
		dc.l Amy_Data+$181C8
		dc.w 176
		dc.l Amy_Runs63
		dc.w $8000+2
		dc.l Amy_Runs41
		dc.w $8000+1
		dc.l Amy_Data+$247E8
		dc.w 176
		dc.l Amy_Data+$22648
		dc.w 240
		dc.l Amy_Runs64
		dc.w $8000+2
		dc.l Amy_Runs65
		dc.w $8000+2
		dc.l Amy_Runs65
		dc.w $8000+2
		dc.l Amy_Data+$11F08
		dc.w 224
		dc.l Amy_Runs66
		dc.w $8000+3
		dc.l Amy_Runs50
		dc.w $8000+1
		dc.l Amy_Data+$222E8
		dc.w 224
		dc.l Amy_Data+$222E8
		dc.w 224
		dc.l Amy_Data+$222E8
		dc.w 224
		dc.l Amy_Data+$222E8
		dc.w 224
		dc.l Amy_Data+$222E8
		dc.w 224
		dc.l Amy_Data+$222E8
		dc.w 224
		dc.l Amy_Data+$17088
		dc.w 176
		dc.l Amy_Data+$19308
		dc.w 176
		dc.l Amy_Runs67
		dc.w $8000+1
		dc.l Amy_Data+$115C8
		dc.w 256
		dc.l Amy_Data+$19708
		dc.w 256
		dc.l Amy_Data+$20488
		dc.w 256
		dc.l Amy_Data+$23408
		dc.w 240
		dc.l Amy_Runs68
		dc.w $8000+1
		dc.l Amy_Data+$1E1E8
		dc.w 256
		dc.l Amy_Data+$25648
		dc.w 256
		dc.l Amy_Runs69
		dc.w $8000+1
		dc.l Amy_Runs70
		dc.w $8000+1
		dc.l Amy_Data+$89E8
		dc.w 240
		dc.l Amy_Data+$25848
		dc.w 240
		dc.l Amy_Data+$12FC8
		dc.w 272
		dc.l Amy_Data+$15628
		dc.w 224
		dc.l Amy_Data+$15FE8
		dc.w 224
		dc.l Amy_Runs71
		dc.w $8000+3
		dc.l Amy_Runs72
		dc.w $8000+1
		dc.l Amy_Data+$237C8
		dc.w 208
		dc.l Amy_Runs73
		dc.w $8000+1
		dc.l Amy_Data+$23B08
		dc.w 224
		dc.l Amy_Runs74
		dc.w $8000+1
		dc.l Amy_Data+$23E28
		dc.w 224
		dc.l Amy_Data+$21288
		dc.w 144
		dc.l Amy_Runs75
		dc.w $8000+3
		dc.l Amy_Data+$1B088
		dc.w 224
		dc.l Amy_Runs11
		dc.w $8000+3
		dc.l Amy_Runs12
		dc.w $8000+3
		dc.l Amy_Data+$161A8
		dc.w 240
		dc.l Amy_Data+$10EC8
		dc.w 256
		dc.l Amy_Runs13
		dc.w $8000+1
		dc.l Amy_Data+$BAE8
		dc.w 256
		dc.l Amy_Data+$A028
		dc.w 256
		dc.l Amy_Runs14
		dc.w $8000+3
		dc.l Amy_Runs15
		dc.w $8000+2
		dc.l Amy_Runs16
		dc.w $8000+2
		dc.l Amy_Runs17
		dc.w $8000+3
		dc.l Amy_Data+$24188
		dc.w 240
		dc.l Amy_Runs18
		dc.w $8000+3
		dc.l Amy_Runs19
		dc.w $8000+1
		dc.l Amy_Data+$E848
		dc.w 272
		dc.l Amy_Data+$EBE8
		dc.w 272
		dc.l Amy_Runs76
		dc.w $8000+2
		dc.l Amy_Data+$17568
		dc.w 272
		dc.l Amy_Data+$F2C8
		dc.w 480
		dc.l Amy_Runs77
		dc.w $8000+1
		dc.l Amy_Data+$9488
		dc.w 480
		dc.l Amy_Runs78
		dc.w $8000+1
		dc.l Amy_Data+$F688
		dc.w 480
		dc.l Amy_Runs79
		dc.w $8000+3
		dc.l Amy_Data+$18688
		dc.w 336
		dc.l Amy_Data+$13FE8
		dc.w 384
		dc.l Amy_Data+$CB48
		dc.w 384
		dc.l Amy_Data+$AC08
		dc.w 336
		dc.l Amy_Data+$A988
		dc.w 320
		dc.l Amy_Data+$9188
		dc.w 384
		dc.l Amy_Runs27
		dc.w $8000+3
		dc.l Amy_Runs57
		dc.w $8000+2
		dc.l Amy_Runs50
		dc.w $8000+1
		dc.l Amy_Data+$1A508
		dc.w 240
		dc.l Amy_Data+$18C48
		dc.w 240
		dc.l Amy_Data+$1EAC8
		dc.w 224
		dc.l Amy_Runs59
		dc.w $8000+3
		dc.l Amy_Runs80
		dc.w $8000+3
		dc.l Amy_Runs81
		dc.w $8000+3
		dc.l Amy_Runs82
		dc.w $8000+1
		dc.l Amy_Runs83
		dc.w $8000+3
		dc.l Amy_Runs84
		dc.w $8000+3
		dc.l Amy_Runs85
		dc.w $8000+3

Amy_BSArt:		; where each frame's tiles are, and how many words; or its list, and $8000 + how many more
		dc.l Amy_Data
		dc.w 0
		dc.l Amy_Data+$17788
		dc.w 272
		dc.l Amy_Data+$26828
		dc.w 304
		dc.l Amy_Data+$24948
		dc.w 288
		dc.l Amy_Data+$21BC8
		dc.w 320
		dc.l Amy_Data+$1DA28
		dc.w 320
		dc.l Amy_Runs86
		dc.w $8000+1
		dc.l Amy_Data+$26A88
		dc.w 304
		dc.l Amy_Data+$1DCA8
		dc.w 336
		dc.l Amy_Data+$17CE8
		dc.w 256
		dc.l Amy_Runs87
		dc.w $8000+3
		dc.l Amy_Data+$179A8
		dc.w 240

Amy_SnowboardArt:		; where each frame's tiles are, and how many words; or its list, and $8000 + how many more
		dc.l Amy_Data
		dc.w 0
		dc.l Amy_Data+$19AE8
		dc.w 384
		dc.l Amy_Runs88
		dc.w $8000+3
		dc.l Amy_Data+$C228
		dc.w 336
		dc.l Amy_Data+$E348
		dc.w 352
		dc.l Amy_Data+$CE48
		dc.w 368
		dc.l Amy_Data+$1CAA8
		dc.w 384
		dc.l Amy_Data+$7BE8
		dc.w 352
		dc.l Amy_Data+$19468
		dc.w 336
		dc.l Amy_Data+$270A8
		dc.w 384
		dc.l Amy_Data+$1C7A8
		dc.w 384
		dc.l Amy_Runs89
		dc.w $8000+1
		dc.l Amy_Data+$27508
		dc.w 384

Amy_LogoArt:		; where each frame's tiles are, and how many words; or its list, and $8000 + how many more
		dc.l Amy_Data
		dc.w 0
		dc.l Amy_Runs27
		dc.w $8000+3
		dc.l Amy_Runs57
		dc.w $8000+2
		dc.l Amy_Runs53
		dc.w $8000+1
		dc.l Amy_Data+$12DE8
		dc.w 240

Amy_DoomsdayArt:		; where each frame's tiles are, and how many words; or its list, and $8000 + how many more
		dc.l Amy_Data+$15288
		dc.w 224
		dc.l Amy_Data+$19908
		dc.w 240
		dc.l Amy_Runs90
		dc.w $8000+1
		dc.l Amy_Data+$79E8
		dc.w 256
		dc.l Amy_Runs91
		dc.w $8000+3
		dc.l Amy_Runs92
		dc.w $8000+3
		dc.l Amy_Runs93
		dc.w $8000+3
		dc.l Amy_Runs94
		dc.w $8000+1
		dc.l Amy_Data+$25A28
		dc.w 224
		dc.l Amy_Data+$25BE8
		dc.w 240
		dc.l Amy_Data+$1C268
		dc.w 208
		dc.l Amy_Data+$1C408
		dc.w 240
		dc.l Amy_Data+$1B248
		dc.w 304
		dc.l Amy_Runs95
		dc.w $8000+3
		dc.l Amy_Data+$8228
		dc.w 288
		dc.l Amy_Data+$A548
		dc.w 320

Amy_Runs0:
		dc.l Amy_Data+$15968
		dc.w 32
		dc.l Amy_Data+$15B48
		dc.w 48
		dc.l Amy_Data+$15A08
		dc.w 32
		dc.l Amy_Data+$15BA8
		dc.w 128

Amy_Runs1:
		dc.l Amy_Data+$18E28
		dc.w 208
		dc.l Amy_Data+$A4E8
		dc.w 16

Amy_Runs2:
		dc.l Amy_Data+$18FC8
		dc.w 80
		dc.l Amy_Data+$18EC8
		dc.w 32
		dc.l Amy_Data+$19068
		dc.w 112
		dc.l Amy_Data+$9BE8
		dc.w 16

Amy_Runs3:
		dc.l Amy_Data+$1D6C8
		dc.w 224
		dc.l Amy_Data+$1BCA8
		dc.w 16

Amy_Runs4:
		dc.l Amy_Data+$B328
		dc.w 48
		dc.l Amy_Data+$B588
		dc.w 208

Amy_Runs5:
		dc.l Amy_Data+$B728
		dc.w 32
		dc.l Amy_Data+$B928
		dc.w 224

Amy_Runs6:
		dc.l Amy_Data+$A028
		dc.w 16
		dc.l Amy_Data+$A388
		dc.w 224

Amy_Runs7:
		dc.l Amy_Data+$13328
		dc.w 288
		dc.l Amy_Data+$99E8
		dc.w 16

Amy_Runs8:
		dc.l Amy_Data+$1E5C8
		dc.w 240
		dc.l Amy_Data+$E788
		dc.w 16

Amy_Runs9:
		dc.l Amy_Data+$9A08
		dc.w 16
		dc.l Amy_Data+$9C08
		dc.w 64
		dc.l Amy_Data+$9AA8
		dc.w 32
		dc.l Amy_Data+$9C88
		dc.w 128

Amy_Runs10:
		dc.l Amy_Data+$7EA8
		dc.w 16
		dc.l Amy_Data+$8068
		dc.w 224

Amy_Runs11:
		dc.l Amy_Data+$16388
		dc.w 64
		dc.l Amy_Data+$16228
		dc.w 48
		dc.l Amy_Data+$16408
		dc.w 96
		dc.l Amy_Data+$16348
		dc.w 32

Amy_Runs12:
		dc.l Amy_Data+$110C8
		dc.w 144
		dc.l Amy_Data+$10FE8
		dc.w 48
		dc.l Amy_Data+$111E8
		dc.w 32
		dc.l Amy_Data+$11088
		dc.w 32

Amy_Runs13:
		dc.l Amy_Data+$A028
		dc.w 96
		dc.l Amy_Data+$A228
		dc.w 176

Amy_Runs14:
		dc.l Amy_Data+$BAE8
		dc.w 48
		dc.l Amy_Data+$BCE8
		dc.w 80
		dc.l Amy_Data+$BC08
		dc.w 48
		dc.l Amy_Data+$BD88
		dc.w 64

Amy_Runs15:
		dc.l Amy_Data+$25DC8
		dc.w 224
		dc.l Amy_Data+$24D68
		dc.w 16
		dc.l Amy_Data+$1F748
		dc.w 16

Amy_Runs16:
		dc.l Amy_Data+$24188
		dc.w 112
		dc.l Amy_Data+$24368
		dc.w 128
		dc.l Amy_Data+$9BE8
		dc.w 16

Amy_Runs17:
		dc.l Amy_Data+$25F88
		dc.w 16
		dc.l Amy_Data+$25DE8
		dc.w 80
		dc.l Amy_Data+$25FA8
		dc.w 144
		dc.l Amy_Data+$1F748
		dc.w 16

Amy_Runs18:
		dc.l Amy_Data+$E848
		dc.w 48
		dc.l Amy_Data+$EA68
		dc.w 96
		dc.l Amy_Data+$E968
		dc.w 32
		dc.l Amy_Data+$EB28
		dc.w 96

Amy_Runs19:
		dc.l Amy_Data+$EBE8
		dc.w 112
		dc.l Amy_Data+$EE08
		dc.w 160

Amy_Runs20:
		dc.l Amy_Data+$14508
		dc.w 160
		dc.l Amy_Data+$9BE8
		dc.w 16

Amy_Runs21:
		dc.l Amy_Data+$8FA8
		dc.w 160
		dc.l Amy_Data+$9168
		dc.w 16
		dc.l Amy_Data+$9108
		dc.w 48

Amy_Runs22:
		dc.l Amy_Data+$220A8
		dc.w 224
		dc.l Amy_Data+$222C8
		dc.w 16
		dc.l Amy_Data+$22288
		dc.w 32

Amy_Runs23:
		dc.l Amy_Data+$13E08
		dc.w 32
		dc.l Amy_Data+$13FC8
		dc.w 16
		dc.l Amy_Data+$13E68
		dc.w 176

Amy_Runs24:
		dc.l Amy_Data+$213A8
		dc.w 208
		dc.l Amy_Data+$21588
		dc.w 16
		dc.l Amy_Data+$21568
		dc.w 16

Amy_Runs25:
		dc.l Amy_Data+$C688
		dc.w 224
		dc.l Amy_Data+$8768
		dc.w 16

Amy_Runs26:
		dc.l Amy_Data+$1A508
		dc.w 32
		dc.l Amy_Data+$1A6E8
		dc.w 208

Amy_Runs27:
		dc.l Amy_Data+$1A888
		dc.w 32
		dc.l Amy_Data+$1AA48
		dc.w 128
		dc.l Amy_Data+$1A9C8
		dc.w 32
		dc.l Amy_Data+$1AB48
		dc.w 48

Amy_Runs28:
		dc.l Amy_Data+$CA08
		dc.w 16
		dc.l Amy_Data+$1A1E8
		dc.w 224

Amy_Runs29:
		dc.l Amy_Data+$23FE8
		dc.w 208
		dc.l Amy_Data+$9468
		dc.w 16

Amy_Runs30:
		dc.l Amy_Data+$16A88
		dc.w 48
		dc.l Amy_Data+$16C68
		dc.w 16
		dc.l Amy_Data+$16B08
		dc.w 144
		dc.l Amy_Data+$16C88
		dc.w 32

Amy_Runs31:
		dc.l Amy_Data+$11948
		dc.w 224
		dc.l Amy_Data+$99E8
		dc.w 16

Amy_Runs32:
		dc.l Amy_Data+$20D08
		dc.w 16
		dc.l Amy_Data+$20F48
		dc.w 224

Amy_Runs33:
		dc.l Amy_Data+$105E8
		dc.w 208
		dc.l Amy_Data+$9BE8
		dc.w 16

Amy_Runs34:
		dc.l Amy_Data+$8848
		dc.w 208
		dc.l Amy_Data+$8768
		dc.w 16

Amy_Runs35:
		dc.l Amy_Data+$20128
		dc.w 16
		dc.l Amy_Data+$11D28
		dc.w 48
		dc.l Amy_Data+$20148
		dc.w 160
		dc.l Amy_Data+$11EA8
		dc.w 32

Amy_Runs36:
		dc.l Amy_Data+$1E3E8
		dc.w 224
		dc.l Amy_Data+$11CC8
		dc.w 32
		dc.l Amy_Data+$A508
		dc.w 16
		dc.l Amy_Data+$1E5A8
		dc.w 16

Amy_Runs37:
		dc.l Amy_Data+$D608
		dc.w 96
		dc.l Amy_Data+$D528
		dc.w 32
		dc.l Amy_Data+$D6C8
		dc.w 16
		dc.l Amy_Data+$D588
		dc.w 64

Amy_Runs38:
		dc.l Amy_Data+$D6E8
		dc.w 16
		dc.l Amy_Data+$D488
		dc.w 48
		dc.l Amy_Data+$D708
		dc.w 96
		dc.l Amy_Data+$D5A8
		dc.w 48

Amy_Runs39:
		dc.l Amy_Data+$D6E8
		dc.w 16
		dc.l Amy_Data+$D488
		dc.w 48
		dc.l Amy_Data+$D708
		dc.w 16
		dc.l Amy_Data+$D8A8
		dc.w 128

Amy_Runs40:
		dc.l Amy_Data+$D6E8
		dc.w 16
		dc.l Amy_Data+$D488
		dc.w 48
		dc.l Amy_Data+$D7C8
		dc.w 112
		dc.l Amy_Data+$D5C8
		dc.w 32

Amy_Runs41:
		dc.l Amy_Data+$EF48
		dc.w 16
		dc.l Amy_Data+$F128
		dc.w 192

Amy_Runs42:
		dc.l Amy_Data+$D9A8
		dc.w 48
		dc.l Amy_Data+$DB68
		dc.w 96
		dc.l Amy_Data+$DAC8
		dc.w 48
		dc.l Amy_Data+$DC28
		dc.w 32

Amy_Runs43:
		dc.l Amy_Data+$11F08
		dc.w 16
		dc.l Amy_Data+$120E8
		dc.w 224

Amy_Runs44:
		dc.l Amy_Data+$20488
		dc.w 160
		dc.l Amy_Data+$20688
		dc.w 16
		dc.l Amy_Data+$205E8
		dc.w 80

Amy_Runs45:
		dc.l Amy_Data+$20488
		dc.w 16
		dc.l Amy_Data+$206A8
		dc.w 16
		dc.l Amy_Data+$204C8
		dc.w 48
		dc.l Amy_Data+$206C8
		dc.w 176

Amy_Runs46:
		dc.l Amy_Data+$20828
		dc.w 16
		dc.l Amy_Data+$20A08
		dc.w 192
		dc.l Amy_Data+$C208
		dc.w 16

Amy_Runs47:
		dc.l Amy_Data+$1F768
		dc.w 224
		dc.l Amy_Data+$9BE8
		dc.w 16

Amy_Runs48:
		dc.l Amy_Data+$18928
		dc.w 32
		dc.l Amy_Data+$18B08
		dc.w 32
		dc.l Amy_Data+$189A8
		dc.w 32
		dc.l Amy_Data+$18B48
		dc.w 128

Amy_Runs49:
		dc.l Amy_Data+$8BC8
		dc.w 32
		dc.l Amy_Data+$8E08
		dc.w 208
		dc.l Amy_Data+$8DC8
		dc.w 32

Amy_Runs50:
		dc.l Amy_Data+$1A888
		dc.w 224
		dc.l Amy_Data+$1A6C8
		dc.w 16

Amy_Runs51:
		dc.l Amy_Data+$13BC8
		dc.w 16
		dc.l Amy_Data+$1FA68
		dc.w 208
		dc.l Amy_Data+$1A6C8
		dc.w 16

Amy_Runs52:
		dc.l Amy_Data+$13BC8
		dc.w 16
		dc.l Amy_Data+$1F928
		dc.w 160

Amy_Runs53:
		dc.l Amy_Data+$11F08
		dc.w 16
		dc.l Amy_Data+$12B28
		dc.w 224

Amy_Runs54:
		dc.l Amy_Data+$12CE8
		dc.w 48
		dc.l Amy_Data+$12B68
		dc.w 64
		dc.l Amy_Data+$12D48
		dc.w 80
		dc.l Amy_Data+$12C88
		dc.w 48

Amy_Runs55:
		dc.l Amy_Data+$215A8
		dc.w 32
		dc.l Amy_Data+$21868
		dc.w 48
		dc.l Amy_Data+$21648
		dc.w 32
		dc.l Amy_Data+$218C8
		dc.w 128

Amy_Runs56:
		dc.l Amy_Data+$215A8
		dc.w 32
		dc.l Amy_Data+$21768
		dc.w 128
		dc.l Amy_Data+$216E8
		dc.w 64

Amy_Runs57:
		dc.l Amy_Data+$1B5E8
		dc.w 192
		dc.l Amy_Data+$17728
		dc.w 16
		dc.l Amy_Data+$9468
		dc.w 16

Amy_Runs58:
		dc.l Amy_Data+$1EAC8
		dc.w 32
		dc.l Amy_Data+$1EC88
		dc.w 48
		dc.l Amy_Data+$1EB68
		dc.w 32
		dc.l Amy_Data+$1ECE8
		dc.w 112

Amy_Runs59:
		dc.l Amy_Data+$125C8
		dc.w 48
		dc.l Amy_Data+$12908
		dc.w 112
		dc.l Amy_Data+$12548
		dc.w 32
		dc.l Amy_Data+$129E8
		dc.w 48

Amy_Runs60:
		dc.l Amy_Data+$16FA8
		dc.w 48
		dc.l Amy_Data+$16E68
		dc.w 32
		dc.l Amy_Data+$17008
		dc.w 64

Amy_Runs61:
		dc.l Amy_Data+$23B08
		dc.w 16
		dc.l Amy_Data+$23CC8
		dc.w 176

Amy_Runs62:
		dc.l Amy_Data+$16A88
		dc.w 16
		dc.l Amy_Data+$16CC8
		dc.w 128

Amy_Runs63:
		dc.l Amy_Data+$11F08
		dc.w 176
		dc.l Amy_Data+$120C8
		dc.w 16
		dc.l Amy_Data+$12088
		dc.w 32

Amy_Runs64:
		dc.l Amy_Data+$FA48
		dc.w 240
		dc.l Amy_Data+$A508
		dc.w 16
		dc.l Amy_Data+$B148
		dc.w 16

Amy_Runs65:
		dc.l Amy_Data+$EF48
		dc.w 240
		dc.l Amy_Data+$A508
		dc.w 16
		dc.l Amy_Data+$B148
		dc.w 16

Amy_Runs66:
		dc.l Amy_Data+$EF48
		dc.w 16
		dc.l Amy_Data+$F128
		dc.w 16
		dc.l Amy_Data+$F2A8
		dc.w 16
		dc.l Amy_Data+$F168
		dc.w 160

Amy_Runs67:
		dc.l Amy_Data+$18488
		dc.w 256
		dc.l Amy_Data+$11208
		dc.w 16

Amy_Runs68:
		dc.l Amy_Data+$24FA8
		dc.w 272
		dc.l Amy_Data+$11068
		dc.w 16

Amy_Runs69:
		dc.l Amy_Data+$24DA8
		dc.w 256
		dc.l Amy_Data+$E308
		dc.w 16

Amy_Runs70:
		dc.l Amy_Data+$20288
		dc.w 256
		dc.l Amy_Data+$9BE8
		dc.w 16

Amy_Runs71:
		dc.l Amy_Data+$1A3A8
		dc.w 160
		dc.l Amy_Data+$1A308
		dc.w 32
		dc.l Amy_Data+$1A4E8
		dc.w 16
		dc.l Amy_Data+$99A8
		dc.w 16

Amy_Runs72:
		dc.l Amy_Data+$1B768
		dc.w 128
		dc.l Amy_Data+$E788
		dc.w 16

Amy_Runs73:
		dc.l Amy_Data+$23968
		dc.w 208
		dc.l Amy_Data+$E788
		dc.w 16

Amy_Runs74:
		dc.l Amy_Data+$22B28
		dc.w 208
		dc.l Amy_Data+$9BE8
		dc.w 16

Amy_Runs75:
		dc.l Amy_Data+$1AD88
		dc.w 32
		dc.l Amy_Data+$1AF48
		dc.w 112
		dc.l Amy_Data+$1AEA8
		dc.w 32
		dc.l Amy_Data+$1B028
		dc.w 48

Amy_Runs76:
		dc.l Amy_Data+$14CA8
		dc.w 416
		dc.l Amy_Data+$94C8
		dc.w 32
		dc.l Amy_Data+$14FE8
		dc.w 64

Amy_Runs77:
		dc.l Amy_Data+$219C8
		dc.w 256
		dc.l Amy_Data+$1E5A8
		dc.w 16

Amy_Runs78:
		dc.l Amy_Data+$1CF28
		dc.w 32
		dc.l Amy_Data+$1D068
		dc.w 224

Amy_Runs79:
		dc.l Amy_Data+$14B08
		dc.w 160
		dc.l Amy_Data+$14A68
		dc.w 32
		dc.l Amy_Data+$14C48
		dc.w 48
		dc.l Amy_Data+$14AC8
		dc.w 32

Amy_Runs80:
		dc.l Amy_Data+$125C8
		dc.w 48
		dc.l Amy_Data+$126E8
		dc.w 112
		dc.l Amy_Data+$12548
		dc.w 32
		dc.l Amy_Data+$127C8
		dc.w 48

Amy_Runs81:
		dc.l Amy_Data+$11F08
		dc.w 16
		dc.l Amy_Data+$122A8
		dc.w 32
		dc.l Amy_Data+$12468
		dc.w 176
		dc.l Amy_Data+$12448
		dc.w 16

Amy_Runs82:
		dc.l Amy_Data+$11F08
		dc.w 16
		dc.l Amy_Data+$122A8
		dc.w 224

Amy_Runs83:
		dc.l Amy_Data+$125C8
		dc.w 112
		dc.l Amy_Data+$124E8
		dc.w 64
		dc.l Amy_Data+$123E8
		dc.w 32
		dc.l Amy_Data+$126A8
		dc.w 32

Amy_Runs84:
		dc.l Amy_Data+$12828
		dc.w 112
		dc.l Amy_Data+$12768
		dc.w 48
		dc.l Amy_Data+$123C8
		dc.w 32
		dc.l Amy_Data+$127C8
		dc.w 48

Amy_Runs85:
		dc.l Amy_Data+$12A48
		dc.w 112
		dc.l Amy_Data+$12988
		dc.w 48
		dc.l Amy_Data+$123C8
		dc.w 32
		dc.l Amy_Data+$129E8
		dc.w 48

Amy_Runs86:
		dc.l Amy_Data+$22E68
		dc.w 304
		dc.l Amy_Data+$17EC8
		dc.w 16

Amy_Runs87:
		dc.l Amy_Data+$17CE8
		dc.w 96
		dc.l Amy_Data+$17EE8
		dc.w 128
		dc.l Amy_Data+$17E88
		dc.w 32
		dc.l Amy_Data+$17FE8
		dc.w 16

Amy_Runs88:
		dc.l Amy_Data+$FDC8
		dc.w 32
		dc.l Amy_Data+$FFA8
		dc.w 80
		dc.l Amy_Data+$FE68
		dc.w 32
		dc.l Amy_Data+$10048
		dc.w 192

Amy_Runs89:
		dc.l Amy_Data+$13B28
		dc.w 368
		dc.l Amy_Data+$7D48
		dc.w 16

Amy_Runs90:
		dc.l Amy_Data+$19148
		dc.w 224
		dc.l Amy_Data+$A528
		dc.w 16

Amy_Runs91:
		dc.l Amy_Data+$1F408
		dc.w 176
		dc.l Amy_Data+$1F128
		dc.w 32
		dc.l Amy_Data+$1F568
		dc.w 80
		dc.l Amy_Data+$196E8
		dc.w 16

Amy_Runs92:
		dc.l Amy_Data+$1EFE8
		dc.w 32
		dc.l Amy_Data+$1F248
		dc.w 16
		dc.l Amy_Data+$1F068
		dc.w 48
		dc.l Amy_Data+$1F268
		dc.w 208

Amy_Runs93:
		dc.l Amy_Data+$1F408
		dc.w 48
		dc.l Amy_Data+$1F488
		dc.w 64
		dc.l Amy_Data+$1F548
		dc.w 16
		dc.l Amy_Data+$1F608
		dc.w 176

Amy_Runs94:
		dc.l Amy_Data+$1EFE8
		dc.w 304
		dc.l Amy_Data+$B148
		dc.w 16

Amy_Runs95:
		dc.l Amy_Data+$A548
		dc.w 48
		dc.l Amy_Data+$A7C8
		dc.w 112
		dc.l Amy_Data+$A688
		dc.w 48
		dc.l Amy_Data+$A8A8
		dc.w 112

Amy_Colours:
		dc.w $E6E, $84A, $628, $04C
