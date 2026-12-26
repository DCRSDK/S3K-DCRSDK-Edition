; Made by tools/build_amy_md.py

Metal_MAP =	Metal_Data+$0
Metal_PEEL_MAP =	Metal_Data+$2558
Metal_DDZ_MAP =	Metal_Data+$2A00
Metal_LIFE_NEM =	Metal_Data+$344A
Metal_DS_FRAME =	Metal_Data+$3644
Metal_DS_TILES =	Metal_Data+$3676
Metal_DS_LIVES =	Metal_Data+$39D6
Metal_CARD_TILES =	Metal_Data+$39F4
Metal_CARD_PALETTE =	Metal_Data+$42B4
Metal_CARD2_TILES =	Metal_Data+$42D4
Metal_CARD2_PALETTE =	Metal_Data+$4B94
Metal_RESULTS_KOSM =	Metal_Data+$4BB4
Metal_SIGN_ART =	Metal_Data+$4E48
Metal_SLOT_ART =	Metal_Data+$5148
Metal_BS_MAP =	Metal_Data+$5348
Metal_BS_PALETTE =	Metal_Data+$5510
Metal_SB_MAP =	Metal_Data+$5530
Metal_SSR_ICON =	Metal_Data+$57F2
Metal_CONTINUE_ICONS =	Metal_Data+$5912
Metal_POSE_MAP =	Metal_Data+$5A52
Metal_POSE_KOSM =	Metal_Data+$5AFC
Metal_POSE_PALETTE =	Metal_Data+$6600
Metal_POSE_SUPER_PALETTE =	Metal_Data+$6620
Metal_LOGO_MAP =	Metal_Data+$6640
Metal_END_STAND =	Metal_Data+$66F0
Metal_END_RIDER =	Metal_Data+$67B0
METAL_BS_MAP_SIZE =	456
METAL_BS_PALETTE_SIZE =	32
METAL_CARD2_PALETTE_SIZE =	32
METAL_CARD2_TILES_SIZE =	2240
METAL_CARD_PALETTE_SIZE =	32
METAL_CARD_TILES_SIZE =	2240
METAL_CONTINUE_ICONS_SIZE =	320
METAL_DDZ_MAP_SIZE =	2634
METAL_DS_FRAME_SIZE =	50
METAL_DS_LIVES_SIZE =	30
METAL_DS_TILES_SIZE =	864
METAL_END_RIDER_SIZE =	16
METAL_END_STAND_SIZE =	192
METAL_LIFE_NEM_SIZE =	506
METAL_LOGO_MAP_SIZE =	176
METAL_MAP_SIZE =	9560
METAL_PEEL_MAP_SIZE =	1098
METAL_POSE_KOSM_SIZE =	2819
METAL_POSE_MAP_SIZE =	170
METAL_POSE_PALETTE_SIZE =	32
METAL_POSE_SUPER_PALETTE_SIZE =	32
METAL_RESULTS_KOSM_SIZE =	659
METAL_SB_MAP_SIZE =	706
METAL_SIGN_ART_SIZE =	768
METAL_SLOT_ART_SIZE =	512
METAL_SSR_ICON_SIZE =	288

Metal_Art:		; where each frame's tiles are, and how many words; or its list, and $8000 + how many more
		dc.l Metal_Data
		dc.w 0
		dc.l Metal_Data+$E6C0
		dc.w 288
		dc.l Metal_Data+$C640
		dc.w 304
		dc.l Metal_Data+$1AA60
		dc.w 240
		dc.l Metal_Data+$F800
		dc.w 288
		dc.l Metal_Data+$9D20
		dc.w 320
		dc.l Metal_Data+$AAE0
		dc.w 304
		dc.l Metal_Data+$18980
		dc.w 240
		dc.l Metal_Runs0
		dc.w $8000+3
		dc.l Metal_Data+$12C20
		dc.w 272
		dc.l Metal_Data+$B820
		dc.w 304
		dc.l Metal_Data+$1B380
		dc.w 240
		dc.l Metal_Data+$DB80
		dc.w 288
		dc.l Metal_Data+$A620
		dc.w 304
		dc.l Metal_Data+$9FA0
		dc.w 320
		dc.l Metal_Data+$199A0
		dc.w 240
		dc.l Metal_Data+$174C0
		dc.w 256
		dc.l Metal_Runs1
		dc.w $8000+1
		dc.l Metal_Data+$CB00
		dc.w 304
		dc.l Metal_Data+$1B560
		dc.w 240
		dc.l Metal_Data+$FEA0
		dc.w 288
		dc.l Metal_Data+$9AA0
		dc.w 320
		dc.l Metal_Data+$C8A0
		dc.w 304
		dc.l Metal_Data+$18B60
		dc.w 240
		dc.l Metal_Runs2
		dc.w $8000+2
		dc.l Metal_Data+$12E40
		dc.w 272
		dc.l Metal_Data+$AFA0
		dc.w 304
		dc.l Metal_Data+$1A120
		dc.w 240
		dc.l Metal_Data+$EF00
		dc.w 288
		dc.l Metal_Data+$CFC0
		dc.w 304
		dc.l Metal_Data+$9820
		dc.w 320
		dc.l Metal_Data+$19B80
		dc.w 240
		dc.l Metal_Data+$15C80
		dc.w 256
		dc.l Metal_Data+$1B740
		dc.w 240
		dc.l Metal_Runs3
		dc.w $8000+3
		dc.l Metal_Data+$1B740
		dc.w 240
		dc.l Metal_Runs3
		dc.w $8000+3
		dc.l Metal_Runs4
		dc.w $8000+3
		dc.l Metal_Data+$14660
		dc.w 256
		dc.l Metal_Runs4
		dc.w $8000+3
		dc.l Metal_Data+$14660
		dc.w 256
		dc.l Metal_Runs5
		dc.w $8000+1
		dc.l Metal_Runs6
		dc.w $8000+3
		dc.l Metal_Runs5
		dc.w $8000+1
		dc.l Metal_Runs6
		dc.w $8000+3
		dc.l Metal_Data+$1B000
		dc.w 240
		dc.l Metal_Data+$172C0
		dc.w 256
		dc.l Metal_Data+$1B000
		dc.w 240
		dc.l Metal_Data+$172C0
		dc.w 256
		dc.l Metal_Data+$17A20
		dc.w 256
		dc.l Metal_Data+$1CFE0
		dc.w 224
		dc.l Metal_Data+$22F00
		dc.w 192
		dc.l Metal_Data+$1D6C0
		dc.w 224
		dc.l Metal_Data+$22AA0
		dc.w 192
		dc.l Metal_Data+$208C0
		dc.w 224
		dc.l Metal_Data+$100E0
		dc.w 288
		dc.l Metal_Data+$1E840
		dc.w 224
		dc.l Metal_Data+$23500
		dc.w 192
		dc.l Metal_Data+$20E00
		dc.w 208
		dc.l Metal_Data+$1FAA0
		dc.w 224
		dc.l Metal_Data+$181A0
		dc.w 256
		dc.l Metal_Runs7
		dc.w $8000+1
		dc.l Metal_Data+$22C20
		dc.w 192
		dc.l Metal_Data+$1ED80
		dc.w 224
		dc.l Metal_Data+$22320
		dc.w 192
		dc.l Metal_Data+$1D1A0
		dc.w 224
		dc.l Metal_Data+$15FA0
		dc.w 256
		dc.l Metal_Data+$185A0
		dc.w 256
		dc.l Metal_Data+$1E680
		dc.w 224
		dc.l Metal_Data+$21E40
		dc.w 208
		dc.l Metal_Data+$23080
		dc.w 192
		dc.l Metal_Data+$1E4C0
		dc.w 224
		dc.l Metal_Data+$E900
		dc.w 288
		dc.l Metal_Data+$DDC0
		dc.w 288
		dc.l Metal_Data+$1A6A0
		dc.w 240
		dc.l Metal_Data+$224A0
		dc.w 192
		dc.l Metal_Data+$1D880
		dc.w 224
		dc.l Metal_Data+$22620
		dc.w 192
		dc.l Metal_Data+$1EA00
		dc.w 224
		dc.l Metal_Data+$10980
		dc.w 272
		dc.l Metal_Data+$17C20
		dc.w 256
		dc.l Metal_Data+$1DA40
		dc.w 224
		dc.l Metal_Data+$21960
		dc.w 208
		dc.l Metal_Data+$217C0
		dc.w 208
		dc.l Metal_Data+$1A880
		dc.w 240
		dc.l Metal_Data+$187A0
		dc.w 240
		dc.l Metal_Data+$1BE60
		dc.w 240
		dc.l Metal_Data+$1C880
		dc.w 240
		dc.l Metal_Data+$195E0
		dc.w 240
		dc.l Metal_Runs8
		dc.w $8000+2
		dc.l Metal_Data+$19F40
		dc.w 240
		dc.l Metal_Data+$1AC40
		dc.w 240
		dc.l Metal_Data+$10540
		dc.w 272
		dc.l Metal_Data+$23800
		dc.w 192
		dc.l Metal_Data+$1CC40
		dc.w 240
		dc.l Metal_Data+$16CC0
		dc.w 256
		dc.l Metal_Data+$22920
		dc.w 192
		dc.l Metal_Data+$21CA0
		dc.w 208
		dc.l Metal_Data+$1BC80
		dc.w 240
		dc.l Metal_Runs9
		dc.w $8000+3
		dc.l Metal_Data+$23680
		dc.w 192
		dc.l Metal_Data+$1CA60
		dc.w 240
		dc.l Metal_Data+$14F60
		dc.w 256
		dc.l Metal_Data+$23380
		dc.w 192
		dc.l Metal_Data+$22180
		dc.w 208
		dc.l Metal_Runs10
		dc.w $8000+1
		dc.l Metal_Data+$1CE20
		dc.w 224
		dc.l Metal_Data+$23AE0
		dc.w 176
		dc.l Metal_Data+$21FE0
		dc.w 208
		dc.l Metal_Data+$F140
		dc.w 288
		dc.l Metal_Data+$20240
		dc.w 224
		dc.l Metal_Data+$227A0
		dc.w 192
		dc.l Metal_Data+$21140
		dc.w 208
		dc.l Metal_Data+$20FA0
		dc.w 208
		dc.l Metal_Data+$14460
		dc.w 256
		dc.l Metal_Data+$183A0
		dc.w 256
		dc.l Metal_Data+$21620
		dc.w 208
		dc.l Metal_Data+$23F00
		dc.w 160
		dc.l Metal_Data+$20C40
		dc.w 224
		dc.l Metal_Data+$23980
		dc.w 176
		dc.l Metal_Data+$B200
		dc.w 304
		dc.l Metal_Data+$A3C0
		dc.w 304
		dc.l Metal_Data+$D220
		dc.w 304
		dc.l Metal_Data+$AD40
		dc.w 304
		dc.l Metal_Data+$BA80
		dc.w 304
		dc.l Metal_Runs11
		dc.w $8000+1
		dc.l Metal_Data+$BF20
		dc.w 304
		dc.l Metal_Data+$CD60
		dc.w 304
		dc.l Metal_Data+$C180
		dc.w 304
		dc.l Metal_Data+$16700
		dc.w 256
		dc.l Metal_Data+$13260
		dc.w 272
		dc.l Metal_Data+$F380
		dc.w 288
		dc.l Metal_Data+$14D60
		dc.w 256
		dc.l Metal_Data+$176C0
		dc.w 256
		dc.l Metal_Data+$1F720
		dc.w 224
		dc.l Metal_Data+$1F100
		dc.w 224
		dc.l Metal_Runs12
		dc.w $8000+3
		dc.l Metal_Runs13
		dc.w $8000+3
		dc.l Metal_Runs14
		dc.w $8000+2
		dc.l Metal_Runs15
		dc.w $8000+2
		dc.l Metal_Data+$17FA0
		dc.w 256
		dc.l Metal_Data+$16EC0
		dc.w 256
		dc.l Metal_Data+$1AE20
		dc.w 240
		dc.l Metal_Runs16
		dc.w $8000+1
		dc.l Metal_Data+$EB40
		dc.w 288
		dc.l Metal_Runs17
		dc.w $8000+3
		dc.l Metal_Runs18
		dc.w $8000+3
		dc.l Metal_Data+$1D360
		dc.w 224
		dc.l Metal_Data+$D6E0
		dc.w 304
		dc.l Metal_Runs19
		dc.w $8000+2
		dc.l Metal_Data+$15360
		dc.w 256
		dc.l Metal_Data+$19D60
		dc.w 240
		dc.l Metal_Data+$19400
		dc.w 240
		dc.l Metal_Data+$19220
		dc.w 240
		dc.l Metal_Data+$1A4C0
		dc.w 240
		dc.l Metal_Runs20
		dc.w $8000+1
		dc.l Metal_Data+$23DA0
		dc.w 176
		dc.l Metal_Data+$B460
		dc.w 304
		dc.l Metal_Runs21
		dc.w $8000+3
		dc.l Metal_Runs22
		dc.w $8000+3
		dc.l Metal_Data+$11AE0
		dc.w 272
		dc.l Metal_Data+$E240
		dc.w 288
		dc.l Metal_Data+$12420
		dc.w 272
		dc.l Metal_Data+$15160
		dc.w 256
		dc.l Metal_Data+$C3E0
		dc.w 304
		dc.l Metal_Data+$E480
		dc.w 288
		dc.l Metal_Data+$12860
		dc.w 272
		dc.l Metal_Data+$9080
		dc.w 336
		dc.l Metal_Runs23
		dc.w $8000+1
		dc.l Metal_Runs24
		dc.w $8000+2
		dc.l Metal_Data+$10320
		dc.w 272
		dc.l Metal_Data+$10BA0
		dc.w 272
		dc.l Metal_Data+$FA40
		dc.w 288
		dc.l Metal_Runs25
		dc.w $8000+3
		dc.l Metal_Runs25
		dc.w $8000+3
		dc.l Metal_Data+$1C220
		dc.w 240
		dc.l Metal_Data+$1C040
		dc.w 240
		dc.l Metal_Data+$E000
		dc.w 288
		dc.l Metal_Runs26
		dc.w $8000+2
		dc.l Metal_Data+$10FE0
		dc.w 272
		dc.l Metal_Data+$13C80
		dc.w 272
		dc.l Metal_Data+$13A60
		dc.w 272
		dc.l Metal_Data+$11240
		dc.w 272
		dc.l Metal_Runs27
		dc.w $8000+1
		dc.l Metal_Data+$15560
		dc.w 256
		dc.l Metal_Runs28
		dc.w $8000+3
		dc.l Metal_Runs29
		dc.w $8000+3
		dc.l Metal_Runs30
		dc.w $8000+3
		dc.l Metal_Runs31
		dc.w $8000+2
		dc.l Metal_Data+$1C220
		dc.w 240
		dc.l Metal_Runs32
		dc.w $8000+1
		dc.l Metal_Data+$1C220
		dc.w 240
		dc.l Metal_Runs32
		dc.w $8000+1
		dc.l Metal_Data+$1C220
		dc.w 240
		dc.l Metal_Runs32
		dc.w $8000+1
		dc.l Metal_Data+$15760
		dc.w 256
		dc.l Metal_Data+$1F8E0
		dc.w 224
		dc.l Metal_Runs33
		dc.w $8000+2
		dc.l Metal_Runs34
		dc.w $8000+2
		dc.l Metal_Data+$89C0
		dc.w 336
		dc.l Metal_Data+$1E140
		dc.w 224
		dc.l Metal_Data+$1DC00
		dc.w 224
		dc.l Metal_Data+$14860
		dc.w 256
		dc.l Metal_Runs35
		dc.w $8000+1
		dc.l Metal_Data+$20400
		dc.w 224
		dc.l Metal_Data+$21480
		dc.w 208
		dc.l Metal_Data+$20A80
		dc.w 224
		dc.l Metal_Data+$21B00
		dc.w 208
		dc.l Metal_Data+$17FA0
		dc.w 256
		dc.l Metal_Data+$16EC0
		dc.w 256
		dc.l Metal_Data+$23200
		dc.w 192
		dc.l Metal_Data+$D480
		dc.w 304
		dc.l Metal_Runs36
		dc.w $8000+2
		dc.l Metal_Data+$11460
		dc.w 272
		dc.l Metal_Runs37
		dc.w $8000+2
		dc.l Metal_Data+$17FA0
		dc.w 256
		dc.l Metal_Data+$16EC0
		dc.w 256
		dc.l Metal_Runs31
		dc.w $8000+2
		dc.l Metal_Data+$1C6A0
		dc.w 240
		dc.l Metal_Runs38
		dc.w $8000+1
		dc.l Metal_Data+$1C6A0
		dc.w 240
		dc.l Metal_Runs38
		dc.w $8000+1
		dc.l Metal_Data+$1C6A0
		dc.w 240
		dc.l Metal_Runs38
		dc.w $8000+1
		dc.l Metal_Data+$23C40
		dc.w 176
		dc.l Metal_Data+$212E0
		dc.w 208
		dc.l Metal_Data+$1DDC0
		dc.w 224
		dc.l Metal_Data+$118C0
		dc.w 272
		dc.l Metal_Runs39
		dc.w $8000+1
		dc.l Metal_Data+$EB40
		dc.w 288
		dc.l Metal_Data+$13620
		dc.w 272
		dc.l Metal_Data+$12640
		dc.w 272
		dc.l Metal_Runs40
		dc.w $8000+1
		dc.l Metal_Data+$16AC0
		dc.w 256
		dc.l Metal_Data+$13840
		dc.w 272
		dc.l Metal_Runs17
		dc.w $8000+3
		dc.l Metal_Data+$14260
		dc.w 256
		dc.l Metal_Data+$116A0
		dc.w 272
		dc.l Metal_Data+$11F20
		dc.w 272
		dc.l Metal_Data+$1BAA0
		dc.w 240
		dc.l Metal_Runs41
		dc.w $8000+2
		dc.l Metal_Runs42
		dc.w $8000+3
		dc.l Metal_Data+$197C0
		dc.w 240
		dc.l Metal_Data+$1EF40
		dc.w 224
		dc.l Metal_Data+$18F20
		dc.w 240
		dc.l Metal_Data+$18D40
		dc.w 240
		dc.l Metal_Data+$15A80
		dc.w 256
		dc.l Metal_Data+$1E300
		dc.w 224
		dc.l Metal_Data+$1EBC0
		dc.w 224
		dc.l Metal_Data+$205C0
		dc.w 224
		dc.l Metal_Data+$170C0
		dc.w 256
		dc.l Metal_Data+$14A60
		dc.w 256
		dc.l Metal_Runs43
		dc.w $8000+1
		dc.l Metal_Data+$14A60
		dc.w 256
		dc.l Metal_Runs43
		dc.w $8000+1
		dc.l Metal_Data+$11D00
		dc.w 272
		dc.l Metal_Data+$D940
		dc.w 288
		dc.l Metal_Data+$11D00
		dc.w 272
		dc.l Metal_Data+$D940
		dc.w 288
		dc.l Metal_Runs44
		dc.w $8000+1
		dc.l Metal_Data+$10760
		dc.w 272
		dc.l Metal_Runs44
		dc.w $8000+1
		dc.l Metal_Data+$10760
		dc.w 272
		dc.l Metal_Data+$10DC0
		dc.w 272
		dc.l Metal_Data+$F5C0
		dc.w 288
		dc.l Metal_Data+$10DC0
		dc.w 272
		dc.l Metal_Data+$F5C0
		dc.w 288

Metal_BSArt:		; where each frame's tiles are, and how many words; or its list, and $8000 + how many more
		dc.l Metal_Data
		dc.w 0
		dc.l Metal_Data+$A880
		dc.w 304
		dc.l Metal_Data+$7CA0
		dc.w 368
		dc.l Metal_Runs45
		dc.w $8000+3
		dc.l Metal_Data+$7CA0
		dc.w 368
		dc.l Metal_Runs45
		dc.w $8000+3
		dc.l Metal_Runs45
		dc.w $8000+3
		dc.l Metal_Data+$7CA0
		dc.w 368
		dc.l Metal_Runs45
		dc.w $8000+3
		dc.l Metal_Runs46
		dc.w $8000+3
		dc.l Metal_Data+$161A0
		dc.w 256
		dc.l Metal_Data+$1DF80
		dc.w 224

Metal_SnowboardArt:		; where each frame's tiles are, and how many words; or its list, and $8000 + how many more
		dc.l Metal_Data
		dc.w 0
		dc.l Metal_Data+$67C0
		dc.w 464
		dc.l Metal_Data+$95A0
		dc.w 320
		dc.l Metal_Data+$8DE0
		dc.w 336
		dc.l Metal_Data+$8460
		dc.w 352
		dc.l Metal_Data+$76E0
		dc.w 368
		dc.l Metal_Runs47
		dc.w $8000+2
		dc.l Metal_Data+$8180
		dc.w 368
		dc.l Metal_Data+$8720
		dc.w 336
		dc.l Metal_Data+$6E80
		dc.w 384
		dc.l Metal_Data+$79C0
		dc.w 368
		dc.l Metal_Data+$6B60
		dc.w 400
		dc.l Metal_Data+$7180
		dc.w 384

Metal_LogoArt:		; where each frame's tiles are, and how many words; or its list, and $8000 + how many more
		dc.l Metal_Data
		dc.w 0
		dc.l Metal_Data+$1C220
		dc.w 240
		dc.l Metal_Runs32
		dc.w $8000+1
		dc.l Metal_Data+$1C040
		dc.w 240
		dc.l Metal_Runs26
		dc.w $8000+2

Metal_Runs0:
		dc.l Metal_Data+$E700
		dc.w 32
		dc.l Metal_Data+$17E20
		dc.w 128
		dc.l Metal_Data+$E820
		dc.w 32
		dc.l Metal_Data+$17F20
		dc.w 64

Metal_Runs1:
		dc.l Metal_Data+$CB00
		dc.w 96
		dc.l Metal_Data+$ED80
		dc.w 192

Metal_Runs2:
		dc.l Metal_Data+$CB00
		dc.w 96
		dc.l Metal_Data+$C960
		dc.w 16
		dc.l Metal_Data+$15E80
		dc.w 144

Metal_Runs3:
		dc.l Metal_Data+$1BA20
		dc.w 32
		dc.l Metal_Data+$1B780
		dc.w 48
		dc.l Metal_Data+$1BA60
		dc.w 32
		dc.l Metal_Data+$1B820
		dc.w 128

Metal_Runs4:
		dc.l Metal_Data+$14660
		dc.w 48
		dc.l Metal_Data+$19100
		dc.w 16
		dc.l Metal_Data+$14700
		dc.w 48
		dc.l Metal_Data+$19120
		dc.w 128

Metal_Runs5:
		dc.l Metal_Data+$C8A0
		dc.w 96
		dc.l Metal_Data+$1A300
		dc.w 144

Metal_Runs6:
		dc.l Metal_Data+$C8A0
		dc.w 96
		dc.l Metal_Data+$1A300
		dc.w 32
		dc.l Metal_Data+$1A420
		dc.w 80
		dc.l Metal_Data+$1A3E0
		dc.w 32

Metal_Runs7:
		dc.l Metal_Data+$1C040
		dc.w 16
		dc.l Metal_Data+$200A0
		dc.w 208

Metal_Runs8:
		dc.l Metal_Data+$1B1E0
		dc.w 32
		dc.l Metal_Data+$15A80
		dc.w 32
		dc.l Metal_Data+$1B220
		dc.w 176

Metal_Runs9:
		dc.l Metal_Data+$12A80
		dc.w 176
		dc.l Metal_Data+$12C00
		dc.w 16
		dc.l Metal_Data+$D860
		dc.w 64
		dc.l Metal_Data+$D920
		dc.w 16

Metal_Runs10:
		dc.l Metal_Data+$1FC60
		dc.w 208
		dc.l Metal_Data+$A800
		dc.w 16

Metal_Runs11:
		dc.l Metal_Data+$BCE0
		dc.w 288
		dc.l Metal_Data+$A800
		dc.w 16

Metal_Runs12:
		dc.l Metal_Data+$1F2C0
		dc.w 80
		dc.l Metal_Data+$1F1A0
		dc.w 32
		dc.l Metal_Data+$1F360
		dc.w 48
		dc.l Metal_Data+$1F240
		dc.w 64

Metal_Runs13:
		dc.l Metal_Data+$1F2C0
		dc.w 48
		dc.l Metal_Data+$1F3C0
		dc.w 32
		dc.l Metal_Data+$1F1A0
		dc.w 32
		dc.l Metal_Data+$1F400
		dc.w 112

Metal_Runs14:
		dc.l Metal_Data+$1F2C0
		dc.w 48
		dc.l Metal_Data+$1F3C0
		dc.w 32
		dc.l Metal_Data+$1F600
		dc.w 144

Metal_Runs15:
		dc.l Metal_Data+$1F2C0
		dc.w 48
		dc.l Metal_Data+$1F3C0
		dc.w 32
		dc.l Metal_Data+$1F4E0
		dc.w 144

Metal_Runs16:
		dc.l Metal_Data+$A620
		dc.w 16
		dc.l Metal_Data+$14080
		dc.w 240

Metal_Runs17:
		dc.l Metal_Data+$EB40
		dc.w 112
		dc.l Metal_Data+$12340
		dc.w 32
		dc.l Metal_Data+$EC80
		dc.w 48
		dc.l Metal_Data+$12380
		dc.w 80

Metal_Runs18:
		dc.l Metal_Data+$EB40
		dc.w 64
		dc.l Metal_Data+$15960
		dc.w 64
		dc.l Metal_Data+$EC80
		dc.w 48
		dc.l Metal_Data+$159E0
		dc.w 80

Metal_Runs19:
		dc.l Metal_Data+$12A80
		dc.w 192
		dc.l Metal_Data+$D860
		dc.w 64
		dc.l Metal_Data+$D920
		dc.w 16

Metal_Runs20:
		dc.l Metal_Data+$22DA0
		dc.w 176
		dc.l Metal_Data+$1FA80
		dc.w 16

Metal_Runs21:
		dc.l Metal_Data+$B460
		dc.w 80
		dc.l Metal_Data+$B6C0
		dc.w 96
		dc.l Metal_Data+$B5C0
		dc.w 48
		dc.l Metal_Data+$B780
		dc.w 80

Metal_Runs22:
		dc.l Metal_Data+$B460
		dc.w 80
		dc.l Metal_Data+$14C60
		dc.w 96
		dc.l Metal_Data+$B5C0
		dc.w 48
		dc.l Metal_Data+$14D20
		dc.w 32

Metal_Runs23:
		dc.l Metal_Data+$9320
		dc.w 320
		dc.l Metal_Data+$9300
		dc.w 16

Metal_Runs24:
		dc.l Metal_Data+$9080
		dc.w 64
		dc.l Metal_Data+$A220
		dc.w 208
		dc.l Metal_Data+$92C0
		dc.w 48

Metal_Runs25:
		dc.l Metal_Data+$151A0
		dc.w 16
		dc.l Metal_Data+$1C520
		dc.w 128
		dc.l Metal_Data+$152E0
		dc.w 32
		dc.l Metal_Data+$1C620
		dc.w 64

Metal_Runs26:
		dc.l Metal_Data+$10FE0
		dc.w 16
		dc.l Metal_Data+$11200
		dc.w 32
		dc.l Metal_Data+$11040
		dc.w 224

Metal_Runs27:
		dc.l Metal_Data+$1BE60
		dc.w 16
		dc.l Metal_Data+$1FE00
		dc.w 208

Metal_Runs28:
		dc.l Metal_Data+$1FFA0
		dc.w 80
		dc.l Metal_Data+$1FE80
		dc.w 32
		dc.l Metal_Data+$20040
		dc.w 48
		dc.l Metal_Data+$1FF20
		dc.w 64

Metal_Runs29:
		dc.l Metal_Data+$F800
		dc.w 32
		dc.l Metal_Data+$13480
		dc.w 112
		dc.l Metal_Data+$F940
		dc.w 32
		dc.l Metal_Data+$13560
		dc.w 96

Metal_Runs30:
		dc.l Metal_Data+$F800
		dc.w 32
		dc.l Metal_Data+$13480
		dc.w 16
		dc.l Metal_Data+$F8A0
		dc.w 32
		dc.l Metal_Data+$178C0
		dc.w 176

Metal_Runs31:
		dc.l Metal_Data+$1C220
		dc.w 80
		dc.l Metal_Data+$1C440
		dc.w 112
		dc.l Metal_Data+$1C3A0
		dc.w 48

Metal_Runs32:
		dc.l Metal_Data+$1C220
		dc.w 208
		dc.l Metal_Data+$1C400
		dc.w 32

Metal_Runs33:
		dc.l Metal_Data+$89C0
		dc.w 160
		dc.l Metal_Data+$8C60
		dc.w 96
		dc.l Metal_Data+$8BC0
		dc.w 80

Metal_Runs34:
		dc.l Metal_Data+$89C0
		dc.w 160
		dc.l Metal_Data+$8D20
		dc.w 96
		dc.l Metal_Data+$8BC0
		dc.w 80

Metal_Runs35:
		dc.l Metal_Data+$1D520
		dc.w 208
		dc.l Metal_Data+$CBC0
		dc.w 16

Metal_Runs36:
		dc.l Metal_Data+$16540
		dc.w 64
		dc.l Metal_Data+$11500
		dc.w 32
		dc.l Metal_Data+$165C0
		dc.w 160

Metal_Runs37:
		dc.l Metal_Data+$11460
		dc.w 192
		dc.l Metal_Data+$11680
		dc.w 16
		dc.l Metal_Data+$11600
		dc.w 64

Metal_Runs38:
		dc.l Metal_Data+$B4A0
		dc.w 16
		dc.l Metal_Data+$FC80
		dc.w 272

Metal_Runs39:
		dc.l Metal_Data+$16700
		dc.w 32
		dc.l Metal_Data+$16900
		dc.w 224

Metal_Runs40:
		dc.l Metal_Data+$13060
		dc.w 256
		dc.l Metal_Data+$118A0
		dc.w 16

Metal_Runs41:
		dc.l Metal_Data+$1B920
		dc.w 112
		dc.l Metal_Data+$1B820
		dc.w 112
		dc.l Metal_Data+$1BA00
		dc.w 16

Metal_Runs42:
		dc.l Metal_Data+$1C880
		dc.w 32
		dc.l Metal_Data+$20780
		dc.w 128
		dc.l Metal_Data+$1C9C0
		dc.w 32
		dc.l Metal_Data+$20880
		dc.w 32

Metal_Runs43:
		dc.l Metal_Data+$12140
		dc.w 256
		dc.l Metal_Data+$A800
		dc.w 16

Metal_Runs44:
		dc.l Metal_Data+$DB80
		dc.w 16
		dc.l Metal_Data+$13EA0
		dc.w 240

Metal_Runs45:
		dc.l Metal_Data+$7CA0
		dc.w 48
		dc.l Metal_Data+$7F80
		dc.w 240
		dc.l Metal_Data+$7EE0
		dc.w 64
		dc.l Metal_Data+$8160
		dc.w 16

Metal_Runs46:
		dc.l Metal_Data+$163A0
		dc.w 192
		dc.l Metal_Data+$16320
		dc.w 32
		dc.l Metal_Data+$16520
		dc.w 16
		dc.l Metal_Data+$16380
		dc.w 16

Metal_Runs47:
		dc.l Metal_Data+$7480
		dc.w 256
		dc.l Metal_Data+$6D80
		dc.w 64
		dc.l Metal_Data+$7680
		dc.w 48

Metal_Colours:
		dc.w $E66, $A44, $822, $008
