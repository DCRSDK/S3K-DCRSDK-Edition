import struct
def kosinski(data):
    """Kosinski stream of literals only plus the end marker, laid out for the
    decoder's eager descriptor refill (a new field is read as soon as the 16th
    bit of the old one is taken, before that bit's bytes)."""
    out=bytearray();desc_at=None;nbits=0;val=0
    def new_desc():
        nonlocal desc_at,nbits,val
        desc_at=len(out);out.extend(b'\0\0');nbits=0;val=0
    def bit(b):
        nonlocal nbits,val
        val|=b<<nbits;nbits+=1;out[desc_at:desc_at+2]=struct.pack('<H',val)
        if nbits==16:new_desc()
    new_desc()
    for b in data:bit(1);out.append(b)
    bit(0);bit(1);out.extend(b'\x00\xf0\x00')
    return bytes(out)
def kosinski_moduled(data):
    out=bytearray(struct.pack('>H',len(data)))
    for i in range(0,len(data),0x1000):
        k=bytearray(kosinski(data[i:i+0x1000]))
        if i+0x1000<len(data):
            while len(k)%16:k.append(0)   # each module padded from its own start
        out+=k
    return bytes(out)
