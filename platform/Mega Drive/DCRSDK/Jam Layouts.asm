; Made by tools/build_layouts_md.py. An entry: zone, act, 0 for objects or 1 for rings, 0, and where it is

Jam_Normal:
		dc.w 94-1
		dc.b $0, 0, 0, 0
		dc.l Jam_Layouts+$6
		dc.b $0, 0, 1, 0
		dc.l AIZ1_Rings
		dc.b $0, 1, 0, 0
		dc.l Jam_Layouts+$39C
		dc.b $0, 1, 1, 0
		dc.l AIZ2_Rings
		dc.b $1, 0, 0, 0
		dc.l Jam_Layouts+$150C
		dc.b $1, 0, 1, 0
		dc.l HCZ1_Rings
		dc.b $1, 1, 0, 0
		dc.l Jam_Layouts+$1E06
		dc.b $1, 1, 1, 0
		dc.l Jam_Layouts+$2A1E
		dc.b $2, 0, 0, 0
		dc.l Jam_Layouts+$2E42
		dc.b $2, 0, 1, 0
		dc.l MGZ1_Rings
		dc.b $2, 1, 0, 0
		dc.l Jam_Layouts+$38CE
		dc.b $2, 1, 1, 0
		dc.l MGZ2_Rings
		dc.b $3, 0, 0, 0
		dc.l Jam_Layouts+$4096
		dc.b $3, 0, 1, 0
		dc.l CNZ1_Rings
		dc.b $3, 1, 0, 0
		dc.l Jam_Layouts+$4B82
		dc.b $3, 1, 1, 0
		dc.l CNZ2_Rings
		dc.b $4, 0, 0, 0
		dc.l Jam_Layouts+$5B90
		dc.b $4, 0, 1, 0
		dc.l FBZ1_Rings
		dc.b $4, 1, 0, 0
		dc.l Jam_Layouts+$65DA
		dc.b $4, 1, 1, 0
		dc.l FBZ2_Rings
		dc.b $5, 0, 0, 0
		dc.l Jam_Layouts+$7048
		dc.b $5, 0, 1, 0
		dc.l ICZ1_Rings
		dc.b $5, 1, 0, 0
		dc.l Jam_Layouts+$7624
		dc.b $5, 1, 1, 0
		dc.l ICZ2_Rings
		dc.b $6, 0, 0, 0
		dc.l Jam_Layouts+$7EB2
		dc.b $6, 0, 1, 0
		dc.l LBZ1_Rings
		dc.b $6, 1, 0, 0
		dc.l Jam_Layouts+$889C
		dc.b $6, 1, 1, 0
		dc.l Jam_Layouts+$9412
		dc.b $7, 0, 0, 0
		dc.l Jam_Layouts+$9A8E
		dc.b $7, 0, 1, 0
		dc.l MHZ1_Rings
		dc.b $7, 1, 0, 0
		dc.l Jam_Layouts+$A84A
		dc.b $7, 1, 1, 0
		dc.l MHZ2_Rings
		dc.b $8, 0, 0, 0
		dc.l Jam_Layouts+$B50A
		dc.b $8, 0, 1, 0
		dc.l SOZ1_Rings
		dc.b $8, 1, 0, 0
		dc.l Jam_Layouts+$C2BA
		dc.b $8, 1, 1, 0
		dc.l Jam_Layouts+$CE1E
		dc.b $9, 0, 0, 0
		dc.l Jam_Layouts+$D2A6
		dc.b $9, 0, 1, 0
		dc.l Jam_Layouts+$E0E6
		dc.b $9, 1, 0, 0
		dc.l Jam_Layouts+$E60E
		dc.b $9, 1, 1, 0
		dc.l LRZ2_Rings
		dc.b $A, 0, 0, 0
		dc.l Jam_Layouts+$F0B8
		dc.b $A, 0, 1, 0
		dc.l SSZ1_Rings
		dc.b $A, 1, 0, 0
		dc.l SSZ2_Sprites
		dc.b $A, 1, 1, 0
		dc.l SSZ2_Rings
		dc.b $B, 0, 0, 0
		dc.l Jam_Layouts+$F5BC
		dc.b $B, 0, 1, 0
		dc.l DEZ1_Rings
		dc.b $B, 1, 0, 0
		dc.l Jam_Layouts+$FE56
		dc.b $B, 1, 1, 0
		dc.l DEZ2_Rings
		dc.b $C, 0, 0, 0
		dc.l DDZ1_Sprites
		dc.b $C, 0, 1, 0
		dc.l Jam_Layouts+$109F6
		dc.b $C, 1, 0, 0
		dc.l DDZ2_Sprites
		dc.b $C, 1, 1, 0
		dc.l SSZ2_Rings
		dc.b $D, 0, 0, 0
		dc.l DDZ2_Sprites
		dc.b $D, 0, 1, 0
		dc.l SSZ2_Rings
		dc.b $D, 1, 0, 0
		dc.l DDZ2_Sprites
		dc.b $D, 1, 1, 0
		dc.l SSZ2_Rings
		dc.b $E, 0, 0, 0
		dc.l ALZ_Sprites
		dc.b $E, 0, 1, 0
		dc.l SSZ2_Rings
		dc.b $E, 1, 0, 0
		dc.l ALZ_Sprites
		dc.b $E, 1, 1, 0
		dc.l SSZ2_Rings
		dc.b $F, 0, 0, 0
		dc.l BPZ_Sprites
		dc.b $F, 0, 1, 0
		dc.l SSZ2_Rings
		dc.b $F, 1, 0, 0
		dc.l BPZ_Sprites
		dc.b $F, 1, 1, 0
		dc.l SSZ2_Rings
		dc.b $10, 0, 0, 0
		dc.l DPZ_Sprites
		dc.b $10, 0, 1, 0
		dc.l SSZ2_Rings
		dc.b $10, 1, 0, 0
		dc.l DPZ_Sprites
		dc.b $10, 1, 1, 0
		dc.l SSZ2_Rings
		dc.b $11, 0, 0, 0
		dc.l CGZ_Sprites
		dc.b $11, 0, 1, 0
		dc.l SSZ2_Rings
		dc.b $11, 1, 0, 0
		dc.l CGZ_Sprites
		dc.b $11, 1, 1, 0
		dc.l SSZ2_Rings
		dc.b $12, 0, 0, 0
		dc.l EMZ_Sprites
		dc.b $12, 0, 1, 0
		dc.l SSZ2_Rings
		dc.b $12, 1, 0, 0
		dc.l EMZ_Sprites
		dc.b $12, 1, 1, 0
		dc.l SSZ2_Rings
		dc.b $13, 0, 0, 0
		dc.l Gumball_Sprites
		dc.b $13, 0, 1, 0
		dc.l SSZ2_Rings
		dc.b $13, 1, 0, 0
		dc.l Gumball_Sprites
		dc.b $13, 1, 1, 0
		dc.l SSZ2_Rings
		dc.b $14, 0, 0, 0
		dc.l Jam_Layouts+$10DBA
		dc.b $14, 1, 0, 0
		dc.l Jam_Layouts+$10DBA
		dc.b $15, 0, 0, 0
		dc.l DDZ2_Sprites
		dc.b $15, 0, 1, 0
		dc.l SSZ2_Rings
		dc.b $15, 1, 0, 0
		dc.l DDZ2_Sprites
		dc.b $15, 1, 1, 0
		dc.l SSZ2_Rings
		dc.b $16, 0, 0, 0
		dc.l LRZ3_Sprites
		dc.b $16, 0, 1, 0
		dc.l LRZ3_Rings
		dc.b $16, 1, 0, 0
		dc.l HPZ_Sprites
		dc.b $16, 1, 1, 0
		dc.l HPZ_Rings
		dc.b $17, 0, 0, 0
		dc.l DDZ2_Sprites
		dc.b $17, 0, 1, 0
		dc.l Jam_Layouts+$11018
		dc.b $17, 1, 0, 0
		dc.l HPZMini_Sprites
		dc.b $17, 1, 1, 0
		dc.l SSZ2_Rings

Jam_Easy:
		dc.w 94-1
		dc.b $0, 0, 0, 0
		dc.l Jam_Layouts+$11044
		dc.b $0, 0, 1, 0
		dc.l AIZ1_Rings
		dc.b $0, 1, 0, 0
		dc.l Jam_Layouts+$113A4
		dc.b $0, 1, 1, 0
		dc.l AIZ2_Rings
		dc.b $1, 0, 0, 0
		dc.l HCZ1_Sprites
		dc.b $1, 0, 1, 0
		dc.l HCZ1_Rings
		dc.b $1, 1, 0, 0
		dc.l Jam_Layouts+$1248A
		dc.b $1, 1, 1, 0
		dc.l Jam_Layouts+$2A1E
		dc.b $2, 0, 0, 0
		dc.l Jam_Layouts+$2E42
		dc.b $2, 0, 1, 0
		dc.l MGZ1_Rings
		dc.b $2, 1, 0, 0
		dc.l Jam_Layouts+$12F8E
		dc.b $2, 1, 1, 0
		dc.l MGZ2_Rings
		dc.b $3, 0, 0, 0
		dc.l Jam_Layouts+$4096
		dc.b $3, 0, 1, 0
		dc.l CNZ1_Rings
		dc.b $3, 1, 0, 0
		dc.l Jam_Layouts+$13630
		dc.b $3, 1, 1, 0
		dc.l CNZ2_Rings
		dc.b $4, 0, 0, 0
		dc.l Jam_Layouts+$5B90
		dc.b $4, 0, 1, 0
		dc.l FBZ1_Rings
		dc.b $4, 1, 0, 0
		dc.l Jam_Layouts+$14542
		dc.b $4, 1, 1, 0
		dc.l FBZ2_Rings
		dc.b $5, 0, 0, 0
		dc.l Jam_Layouts+$7048
		dc.b $5, 0, 1, 0
		dc.l ICZ1_Rings
		dc.b $5, 1, 0, 0
		dc.l Jam_Layouts+$14D2E
		dc.b $5, 1, 1, 0
		dc.l ICZ2_Rings
		dc.b $6, 0, 0, 0
		dc.l Jam_Layouts+$154DE
		dc.b $6, 0, 1, 0
		dc.l LBZ1_Rings
		dc.b $6, 1, 0, 0
		dc.l Jam_Layouts+$15ECE
		dc.b $6, 1, 1, 0
		dc.l Jam_Layouts+$169C6
		dc.b $7, 0, 0, 0
		dc.l Jam_Layouts+$17042
		dc.b $7, 0, 1, 0
		dc.l MHZ1_Rings
		dc.b $7, 1, 0, 0
		dc.l Jam_Layouts+$17DB6
		dc.b $7, 1, 1, 0
		dc.l MHZ2_Rings
		dc.b $8, 0, 0, 0
		dc.l Jam_Layouts+$B50A
		dc.b $8, 0, 1, 0
		dc.l SOZ1_Rings
		dc.b $8, 1, 0, 0
		dc.l Jam_Layouts+$18A40
		dc.b $8, 1, 1, 0
		dc.l Jam_Layouts+$CE1E
		dc.b $9, 0, 0, 0
		dc.l Jam_Layouts+$19526
		dc.b $9, 0, 1, 0
		dc.l Jam_Layouts+$1A17A
		dc.b $9, 1, 0, 0
		dc.l Jam_Layouts+$E60E
		dc.b $9, 1, 1, 0
		dc.l LRZ2_Rings
		dc.b $A, 0, 0, 0
		dc.l Jam_Layouts+$1A6A2
		dc.b $A, 0, 1, 0
		dc.l Jam_Layouts+$1ABA6
		dc.b $A, 1, 0, 0
		dc.l SSZ2_Sprites
		dc.b $A, 1, 1, 0
		dc.l SSZ2_Rings
		dc.b $B, 0, 0, 0
		dc.l Jam_Layouts+$1AE8A
		dc.b $B, 0, 1, 0
		dc.l DEZ1_Rings
		dc.b $B, 1, 0, 0
		dc.l Jam_Layouts+$1B724
		dc.b $B, 1, 1, 0
		dc.l DEZ2_Rings
		dc.b $C, 0, 0, 0
		dc.l Jam_Layouts+$1C28E
		dc.b $C, 0, 1, 0
		dc.l Jam_Layouts+$109F6
		dc.b $C, 1, 0, 0
		dc.l DDZ2_Sprites
		dc.b $C, 1, 1, 0
		dc.l SSZ2_Rings
		dc.b $D, 0, 0, 0
		dc.l DDZ2_Sprites
		dc.b $D, 0, 1, 0
		dc.l SSZ2_Rings
		dc.b $D, 1, 0, 0
		dc.l DDZ2_Sprites
		dc.b $D, 1, 1, 0
		dc.l SSZ2_Rings
		dc.b $E, 0, 0, 0
		dc.l ALZ_Sprites
		dc.b $E, 0, 1, 0
		dc.l SSZ2_Rings
		dc.b $E, 1, 0, 0
		dc.l ALZ_Sprites
		dc.b $E, 1, 1, 0
		dc.l SSZ2_Rings
		dc.b $F, 0, 0, 0
		dc.l BPZ_Sprites
		dc.b $F, 0, 1, 0
		dc.l SSZ2_Rings
		dc.b $F, 1, 0, 0
		dc.l BPZ_Sprites
		dc.b $F, 1, 1, 0
		dc.l SSZ2_Rings
		dc.b $10, 0, 0, 0
		dc.l DPZ_Sprites
		dc.b $10, 0, 1, 0
		dc.l SSZ2_Rings
		dc.b $10, 1, 0, 0
		dc.l DPZ_Sprites
		dc.b $10, 1, 1, 0
		dc.l SSZ2_Rings
		dc.b $11, 0, 0, 0
		dc.l CGZ_Sprites
		dc.b $11, 0, 1, 0
		dc.l SSZ2_Rings
		dc.b $11, 1, 0, 0
		dc.l CGZ_Sprites
		dc.b $11, 1, 1, 0
		dc.l SSZ2_Rings
		dc.b $12, 0, 0, 0
		dc.l EMZ_Sprites
		dc.b $12, 0, 1, 0
		dc.l SSZ2_Rings
		dc.b $12, 1, 0, 0
		dc.l EMZ_Sprites
		dc.b $12, 1, 1, 0
		dc.l SSZ2_Rings
		dc.b $13, 0, 0, 0
		dc.l Gumball_Sprites
		dc.b $13, 0, 1, 0
		dc.l SSZ2_Rings
		dc.b $13, 1, 0, 0
		dc.l Gumball_Sprites
		dc.b $13, 1, 1, 0
		dc.l SSZ2_Rings
		dc.b $14, 0, 0, 0
		dc.l Jam_Layouts+$10DBA
		dc.b $14, 1, 0, 0
		dc.l Jam_Layouts+$10DBA
		dc.b $15, 0, 0, 0
		dc.l DDZ2_Sprites
		dc.b $15, 0, 1, 0
		dc.l SSZ2_Rings
		dc.b $15, 1, 0, 0
		dc.l DDZ2_Sprites
		dc.b $15, 1, 1, 0
		dc.l SSZ2_Rings
		dc.b $16, 0, 0, 0
		dc.l LRZ3_Sprites
		dc.b $16, 0, 1, 0
		dc.l LRZ3_Rings
		dc.b $16, 1, 0, 0
		dc.l HPZ_Sprites
		dc.b $16, 1, 1, 0
		dc.l HPZ_Rings
		dc.b $17, 0, 0, 0
		dc.l DDZ2_Sprites
		dc.b $17, 0, 1, 0
		dc.l Jam_Layouts+$11018
		dc.b $17, 1, 0, 0
		dc.l HPZMini_Sprites
		dc.b $17, 1, 1, 0
		dc.l SSZ2_Rings
