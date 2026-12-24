#!/usr/bin/env python3
# Makes 'DCRSDK/SK Title Data.asm', 'DCRSDK/SK Title Words.unc' and
# 'DCRSDK/Blue Sphere Title Data.asm' from the C version's
# letters. Run in the skdisasm folder: build_sk_title_md.py <the C version's folder>
import re,sys
s=open(sys.argv[1]+'/src/dcrsdk_sk_letters.h').read()
L={m[1]:(int(m[2]),re.findall(r'"([^"]*)"',m[3])) for m in re.finditer(r"\{ '(.)', (\d+), \{(.*?)\} \}",s,re.S)}
WORDS=['1 PLAYER','COMPETITION','OPTIONS','SOUND TEST'];SPACE=5
C={(0,1):dict(W=11,g=10,B=7,D=5),(0,0):dict(W=9,g=5,B=5,D=4),(1,1):dict(W=11,g=11,B=8,D=6),(1,0):dict(W=9,g=9,B=6,D=2)}
width=lambda w:sum(SPACE if c==' ' else L[c][0] for c in w)
def tiles(w,k,lit):
    cols=(width(w)+7)//8;px=[[0]*(cols*8) for _ in range(16)];x=0
    for c in w:
        if c!=' ':
            for r,row in enumerate(L[c][1]):
                for i,p in enumerate(row[:L[c][0]]):px[r][x+i]=C[k,lit].get(p,0)
        x+=SPACE if c==' ' else L[c][0]
    out=bytearray()
    for c in range(cols):
        for y in range(16):
            r=px[y][c*8:c*8+8];out+=bytes(r[i]<<4|r[i+1] for i in range(0,8,2))
    return out
out='; Made by tools/build_sk_title_md.py\n\n';art=bytearray();t=0;maps='';mid=130
for i,w in enumerate(WORDS):
    m=mid+(width(WORDS[1])-width(WORDS[3]))//2 if i>1 else mid
    cols=(width(w)+7)//8;out+=f'SKWORD{i}_X =\t{128+m-width(w)//2}\nSKWORD{i}_TILE =\t{t}\n';t+=cols*2
    n=(cols+3)//4;maps+=f'.w{i}:\tdc.w {n}\n'+''.join(f'\t\tdc.w ${(min(4,cols-c)-1)<<2|1:X}, {c*2}, {c*8}\n' for c in range(0,cols,4))
out+=f'SKWORD4_TILE =\t{t}\n\nMap_SKWords:\n'+''.join(f'\t\tdc.w .w{i}-Map_SKWords\n' for i in range(4))+maps
for lit in(0,1):
    for i,w in enumerate(WORDS):art+=tiles(w,i>1,lit)
open('DCRSDK/SK Title Words.unc','wb').write(art)
# PRESS START, before the menu, in COMPETITION's place in VRAM: the two never show together
PRESS='PRESS START';n=(width(PRESS)+7)//8;assert n<=(width(WORDS[1])+7)//8
open('DCRSDK/SK Press Start.unc','wb').write(tiles(PRESS,0,1))
out+=f'\nSKPRESS_X =\t{128+mid-width(PRESS)//2}\nSKPRESS_TILES =\t{n*2}\nMap_SKPressStart:\n\t\tdc.w .w-Map_SKPressStart\n.w:\tdc.w {(n+3)//4}\n'+''.join(f'\t\tdc.w ${(min(4,n-c)-1)<<2|1:X}, {c*2}, {c*8}\n' for c in range(0,n,4))
# the credit: 2, 0, 6, D, C, R, K as on the S3&K title, and an S
G=[".ffffff.,ff1111ff,fffff11f,.ff111ff,ff11fff.,f11ffff.,f111111f,ffffffff",".ffffff.,ff1111ff,f11ff11f,f11ff11f,f11ff11f,f11ff11f,ff1111ff,.ffffff.",
".ffffff.,ff11111f,f11fffff,f11111ff,f11ff11f,f11ff11f,ff1111ff,.ffffff.","ffffff..,f11111f.,f11ff11f,f11ff11f,f11ff11f,f11ff11f,f11111ff,fffffff.",
".fffffff,ff11111f,f11fffff,f11f....,f11f....,f11fffff,ff11111f,.fffffff","ffffff..,f11111f.,f11ff11f,f11111ff,f11f11f.,f11ff11f,f11ff11f,ffffffff",
"ffff.fff,f11ff11f,f11f11ff,f1111ff.,f1111ff.,f11f11ff,f11ff11f,ffff.fff",".fffffff,ff11111f,f11fffff,ff1111ff,fffff11f,fffff11f,f11111ff,fffffff."]
out+='\nMap_SKCredit:\n\t\tdc.w 2\n\t\tdc.w 10\n'+''.join(f'\t\tdc.w 0, {g}, {x}\n' for g,x in((0,0),(1,8),(0,16),(2,24),(3,40),(4,48),(5,56),(7,64),(3,72),(6,80)))
tile=lambda rows,c:'\t\tdc.l '+', '.join('$'+r.translate(str.maketrans('.f1e','0'+c+'E')) for r in rows)+'\n'
out+='ArtUnc_SKCredit:\n'+''.join(tile(g.split(','),'1B') for g in G)
open('DCRSDK/SK Title Data.asm','w').write(out)

# Blue Sphere's title: its menu letters are two tiles each. P, N and 1 are drawn here
D=dict(P="........,11111e..,111111e.,11ee11e.,11e.11e.,111111e.,11111e..,11eeee..,11e.....,11e.....,11e.....,eee.....",
 N="........,11e.11e.,111.11e.,111111e.,111111e.,11e111e.,11ee11e.,11e.11e.,11e.11e.,11e.11e.,11e.11e.,eee.eee.")
D['1']="........,..11e...,.111e...,1111e...,ee11e...,..11e...,..11e...,..11e...,..11e...,..11e...,..11e...,..eee..."
# and PRESS START, for the S3&K title and the prototype 1103's, after OPTIONS in 'Title Menu.asm'
P=re.search(r'press_start_word\[8\] = \{(.*?)\};',open(sys.argv[1]+'/src/dcrsdk_title_menu.c').read(),re.S)[1]
P=[r.translate(str.maketrans('.fa','0FA')) for r in re.findall(r'"([^"]*)"',P)]
open('DCRSDK/Title Press Start.unc','wb').write(b''.join(bytes.fromhex(r[t*8:t*8+8]) for t in range(12) for r in P))
letter={c:f'BSMENU_ART_TILE+{8+2*i}' for i,c in enumerate('PN1')}
letter.update({c:f'ArtTile_BlueSphere_Misc+{2*(2+i)}' for i,c in enumerate('LEVCOD:')});letter.update({c:f'ArtTile_BlueSphere_Misc+{2*(29+i)}' for i,c in enumerate('IFUTYMAXSGR')})
out='; Made by tools/build_sk_title_md.py\n\nMap_BSWords:\n'+''.join(f'\t\tdc.w .w{i}-Map_BSWords\n' for i in range(5))
for i,w in enumerate(WORDS+[PRESS]):
    out+=f'.w{i}:\tdc.w {len(w.replace(" ",""))}\n'+''.join(f'\t\tdc.w 1, {letter[c]}, {8*k-4*len(w)}\n' for k,c in enumerate(w) if c!=' ')
out+='ArtUnc_BSCredit:\n'+''.join(tile(g.split(','),'F1') for g in G)
for c in 'PN1':
    r=D[c].split(',')+['........']*4;out+=tile(r[:8],'F1')+tile(r[8:],'F1')
open('DCRSDK/Blue Sphere Title Data.asm','w').write(out)
