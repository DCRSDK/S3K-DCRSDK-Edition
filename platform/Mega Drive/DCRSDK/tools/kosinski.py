"""Kosinski, packed as small as the format allows, and unpacked. Used by the other tools here."""
def unkos(d,p=0):
    o=bytearray();bits=0;n=0
    def bit():
        nonlocal p,bits,n
        b=bits&1;bits>>=1;n-=1
        if n==0:bits=d[p]|d[p+1]<<8;p+=2;n=16
        return b
    bits=d[p]|d[p+1]<<8;p+=2;n=16
    while 1:
        if bit():o.append(d[p]);p+=1;continue
        if bit():
            lo,hi=d[p],d[p+1];p+=2;off=(lo|(hi&0xf8)<<5)-8192;c=hi&7
            if c==0:
                c=d[p];p+=1
                if c==0:return bytes(o),p
                if c==1:continue
                c+=1
            else:c+=2
        else:
            c=bit()*2;c+=bit();c+=2;off=d[p]-256;p+=1
        for _ in range(c):o.append(o[off])
def kos(d):
    N=len(d);INF=1<<30;cost=[INF]*(N+1);cost[N]=0;ch=[None]*N
    pos={};cand=[None]*N
    for i in range(N):
        k=d[i:i+2];c=[]
        if len(k)==2:
            c=[j for j in pos.get(k,[]) if i-j<=8192];pos.setdefault(k,[]).append(i)
        L=0;near=[]                     # the nearest place for each length
        for j in reversed(c):
            n=2
            while n<256 and i+n<N and d[j+n]==d[i+n]:n+=1
            if n>L:near.append((n,i-j));L=n
            if L==256:break
        cand[i]=near
    for i in range(N-1,-1,-1):
        cost[i]=9+cost[i+1];ch[i]=(1,0);lo=2
        for n,b in cand[i]:
            for l in range(lo,min(n,N-i)+1):
                opts=[]
                if l<=5 and b<=256:opts.append(12)
                if 3<=l<=9:opts.append(18)
                if l>=3 and l>9:opts.append(26)
                if not opts:continue
                v=min(opts)+cost[i+l]
                if v<cost[i]:cost[i]=v;ch[i]=(l,b)
            lo=n+1
    out=bytearray();bits=[];data=bytearray();desc=[0]
    out+=b'\0\0';dp=0;n=0;w=0
    def put(b):
        nonlocal dp,n,w
        w|=b<<n;n+=1
        if n==16:
            out[dp]=w&255;out[dp+1]=w>>8;dp=len(out);out.extend(b'\0\0');n=0;w=0
    i=0
    while i<N:
        l,b=ch[i]
        if l==1:put(1);out.append(d[i])
        elif l<=5 and b<=256:
            put(0);put(0);put((l-2)>>1);put((l-2)&1);out.append(256-b)
        else:
            put(0);put(1);o=8192-b;out.append(o&255);h=(o>>5)&0xf8
            if l<=9:out.append(h|(l-2))
            else:out.append(h);out.append(l-1)
        i+=l
    put(0);put(1);out+=b'\0\xf0\0'
    out[dp]=w&255;out[dp+1]=w>>8
    if len(out)&1:out.append(0)
    r=bytes(out);assert unkos(r)[0]==d;return r
