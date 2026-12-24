; Made by tools/build_sk_title_md.py

SKWORD0_X =	212
SKWORD0_TILE =	0
SKWORD1_X =	189
SKWORD1_TILE =	24
SKWORD2_X =	218
SKWORD2_TILE =	60
SKWORD3_X =	199
SKWORD3_TILE =	84
SKWORD4_TILE =	118

Map_SKWords:
		dc.w .w0-Map_SKWords
		dc.w .w1-Map_SKWords
		dc.w .w2-Map_SKWords
		dc.w .w3-Map_SKWords
.w0:	dc.w 3
		dc.w $D, 0, 0
		dc.w $D, 8, 32
		dc.w $D, 16, 64
.w1:	dc.w 5
		dc.w $D, 0, 0
		dc.w $D, 8, 32
		dc.w $D, 16, 64
		dc.w $D, 24, 96
		dc.w $5, 32, 128
.w2:	dc.w 3
		dc.w $D, 0, 0
		dc.w $D, 8, 32
		dc.w $D, 16, 64
.w3:	dc.w 5
		dc.w $D, 0, 0
		dc.w $D, 8, 32
		dc.w $D, 16, 64
		dc.w $D, 24, 96
		dc.w $1, 32, 128

SKPRESS_X =	186
SKPRESS_TILES =	36
Map_SKPressStart:
		dc.w .w-Map_SKPressStart
.w:	dc.w 5
		dc.w $D, 0, 0
		dc.w $D, 8, 32
		dc.w $D, 16, 64
		dc.w $D, 24, 96
		dc.w $5, 32, 128

Map_SKCredit:
		dc.w 2
		dc.w 10
		dc.w 0, 0, 0
		dc.w 0, 1, 8
		dc.w 0, 0, 16
		dc.w 0, 2, 24
		dc.w 0, 3, 40
		dc.w 0, 4, 48
		dc.w 0, 5, 56
		dc.w 0, 7, 64
		dc.w 0, 3, 72
		dc.w 0, 6, 80
ArtUnc_SKCredit:
		dc.l $01111110, $11BBBB11, $11111BB1, $011BBB11, $11BB1110, $1BB11110, $1BBBBBB1, $11111111
		dc.l $01111110, $11BBBB11, $1BB11BB1, $1BB11BB1, $1BB11BB1, $1BB11BB1, $11BBBB11, $01111110
		dc.l $01111110, $11BBBBB1, $1BB11111, $1BBBBB11, $1BB11BB1, $1BB11BB1, $11BBBB11, $01111110
		dc.l $11111100, $1BBBBB10, $1BB11BB1, $1BB11BB1, $1BB11BB1, $1BB11BB1, $1BBBBB11, $11111110
		dc.l $01111111, $11BBBBB1, $1BB11111, $1BB10000, $1BB10000, $1BB11111, $11BBBBB1, $01111111
		dc.l $11111100, $1BBBBB10, $1BB11BB1, $1BBBBB11, $1BB1BB10, $1BB11BB1, $1BB11BB1, $11111111
		dc.l $11110111, $1BB11BB1, $1BB1BB11, $1BBBB110, $1BBBB110, $1BB1BB11, $1BB11BB1, $11110111
		dc.l $01111111, $11BBBBB1, $1BB11111, $11BBBB11, $11111BB1, $11111BB1, $1BBBBB11, $11111110
