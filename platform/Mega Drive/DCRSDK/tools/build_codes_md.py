import re
import os,sys
# python3 build_codes_md.py <the C version's folder>: makes 'Codes Data.asm' from its code book
SRC=os.path.join(sys.argv[1],'src','dcrsdk_codes.c')
s=open(SRC).read()
book=[]
b=s[s.index('} book[] = {'):s.index('#define BOOK_COUNT')]
for m in re.finditer(r'\{ "([^"]*)", "([^"]*)",\s*(IN_LEVELS|IN_SPECIAL_STAGES|GAME_GENIE), FOR_(\w+), DCRSDK_GG_(\w+),\s*((?:"[^"]*"\s*)+)\}',b):
    book.append(dict(name=m[1],code=m[2],time=m[3],group=m[4],gg=m[5],about=''.join(re.findall(r'"([^"]*)"',m[6]))))
ch={}
c=s[s.index('} choices[] = {'):s.index('#define CHOICE_COUNT')]
for m in re.finditer(r'\{ DCRSDK_GG_(\w+), "([^"]*)", "([^"]*)", (\w+) \}',c):ch.setdefault(m[1],[]).append((m[2],m[3],int(m[4],0)))
assert len(re.findall(r'\n    \{ "',b))==len(book),(len(book))
order=['SONIC_SUPER_EMERALDS','SONIC_SUPER_RINGS','KNUCKLES_SUPER_EMERALDS','KNUCKLES_SUPER_RINGS','SONIC_JUMP_HEIGHT','KNUCKLES_JUMP_HEIGHT','RING_WORTH','SS_RING_WORTH','BONUS_STAGE']
off=[7,50,7,50,0x680,0x600,1,1,0]
assert set(order)==set(ch)
ar=[x for x in book if x['time']!='GAME_GENIE'];gg=[x for x in book if x['time']=='GAME_GENIE' and x['gg'] not in ch]
def slug(x):return 'AR_%s_%s'%(x['group'],re.sub(r'\W+','_',x['name'].replace("'",'')))
for x in ar:x['id']=slug(x)
for x in book:
    if x['time']=='GAME_GENIE':x['id']=x['gg']
flags=ar+gg
groups=["SONIC","KNUCKLES","TAILS","EVERYONE","MUSIC","SPECIAL_STAGES"]
o='''; ===========================================================================
; DCRSDK Edition: the Action Replay and Game Genie code book
; Made from src/dcrsdk_codes.c, which says where each code comes from.
;
; CODE_ numbers under CODE_COUNT are bits in DCRSDK_code_bits, tested with codeon. From
; CODE_CHOICE each has choices and is a byte in DCRSDK_code_choices, 0 for off.
; SRAM stores them in this order, so new ones go on the end of their list.
; ===========================================================================

'''
for i,x in enumerate(flags):o+=f"CODE_{x['id']} =\t{i}\n"
o+=f"CODE_COUNT =\t{len(flags)}\nCODE_CHOICE =\t$80\n"
for i,k in enumerate(order):o+=f"CODE_{k} =\tCODE_CHOICE+{i}\n"
o+=f"CODE_CHOICES =\t{len(order)}\nCODE_AR_COUNT =\t{len(ar)}\n"
o+='''	if (CODE_COUNT+7)/8>DCRSDK_CODE_BITS
		fatal "DCRSDK_code_bits is too small"
	endif
	if CODE_AR_COUNT>24
		fatal "DCRSDK_CodesWrite looks at three bytes of bits for these"
	endif

; What each choice is, off first: 8 words for each code
DCRSDK_CodeWords:
'''
for k,d in zip(order,off):
    v=[d]+[z[2] for z in ch[k]];v+=[d]*(8-len(v));o+='\t\tdc.w '+', '.join('$%X'%z for z in v)+f'\t; {k}\n'
o+='''
; Each choice's name, and its code's text
DCRSDK_CodeChoices:
'''
for k in order:o+=f'\t\tdc.w CodeVals_{k}-DCRSDK_CodeChoices, CodeTexts_{k}-DCRSDK_CodeChoices\n'
for k in order:
    o+=f"CodeVals_{k}:\toptvalues "+','.join('"%s"'%z for z in ['OFF']+[z[0] for z in ch[k]])+'\n'
    o+=f"CodeTexts_{k}:\n"+''.join(f'\t\topttext "{z[1]}"\n' for z in ch[k])
o+='''		even

; Action Replay codes: for a level or a special stage, the bytes to write as each frame
; ends. A code's number, how many, then each address and byte.
'''
for t,lab in(('IN_LEVELS','DCRSDK_CodesLevel'),('IN_SPECIAL_STAGES','DCRSDK_CodesStage')):
    o+=lab+':\n'
    for x in ar:
        if x['time']!=t:continue
        w=[]
        for p in x['code'].split('+'):
            a,v=p.split(':');a=int(a,16)&0xffff
            for j in range(0,len(v),2):w.append((a+j//2,int(v[j:j+2],16)))
        o+=f"\t\tdc.w CODE_{x['id']}, {len(w)}-1"+''.join(f', ${a:X}, ${v:X}' for a,v in w)+'\n'
    o+='\t\tdc.w -1\n'
def page(lab,L):
    r=lab+':\n\t\toptpage 1,-1\n'
    for g in groups:
        G=[x for x in L if x['group']==g]
        if not G:continue
        r+=f'\t\toptheading "{g.replace("_"," ")}"\n'
        for x in G:
            r+=f"\t\toptcode CODE_{x['id']},\"{x['name']}\"\n"
            t=('' if x['gg'] in ch else x['code'])+' - '+x['about']
            while t:
                k=len(t) if len(t)<=108 else t.rfind(' ',0,108)+1
                r+=f'\t\topthelp "{t[:k]}"\n';t=t[k:]
            r+='\t\toptend\n'
        
    return r+'\t\toptpageend\n\n'
o+='\n'+page('OM_Lines_ActionReplay',[x for x in book if x['time']!='GAME_GENIE'])+page('OM_Lines_GameGenie',[x for x in book if x['time']=='GAME_GENIE'])
o+='OM_Lines_MyCodes:\n\t\toptpage 2,0\n'+''.join(f'\t\toptrecord OM_KIND_MYCODE,{i},1," "\n\t\toptend\n' for i in range(10))+'\t\toptpageend\n'
o+='''
OM_MyCodeHelp:
		opthelp "AN ACTION REPLAY CODE OF YOUR OWN: AN ADDRESS IN RAM, AND THE BYTE OR WORD TO KEEP THERE IN LEVELS AND SPECIAL "
		opthelp "STAGES. C: TYPE IT IN. A: ON OR OFF. AN ADDRESS OF 0000 EMPTIES THE SLOT. A GAME GENIE CODE CHANGES THE CARTRIDGE "
		opttext "ITSELF, SO THE ONES THAT WORK ARE ON THE GAME GENIE PAGE."
		even
'''
open(os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','Codes Data.asm'),'w').write(o)
print(len(ar),len(gg),len(order),len(o))
print(max(len(x['name']) for x in book))
