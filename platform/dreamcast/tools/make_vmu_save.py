"""Wrap a raw S3K-C 1 KiB SRAM image as a BIOS-icon VMI/VMS pair."""
import argparse, binascii, datetime, hashlib, json, struct
from pathlib import Path
parser=argparse.ArgumentParser()
parser.add_argument('sram',type=Path)
parser.add_argument('output',type=Path)
args=parser.parse_args()
root=Path(__file__).resolve().parent.parent
payload=args.sram.read_bytes()
assert len(payload)==1024, 'Expected 1024-byte S3K-C cartridge SRAM'
art=(root/'assets/vmu/ICONDATA.VMS').read_bytes()
color=struct.unpack_from('<I',art,20)[0]
palette=art[color:color+32]
icon=art[color+32:color+544]
assert len(palette)==32 and len(icon)==512
header=bytearray(128)
header[0:16]=b'S3K-C save'.ljust(16,b' ')
header[16:48]=b'Sonic 3 & Knuckles'.ljust(32,b' ')
header[48:64]=b'S3KC'.ljust(16,b'\0')
struct.pack_into('<HHHHI',header,64,1,0,0,0,len(payload))
header[96:128]=palette
package=header+icon+payload
struct.pack_into('<H',package,70,binascii.crc_hqx(package,0))
# Transfer tools expect whole 512-byte blocks; KOS CRC covers the logical size.
package+=bytes((-len(package))%512)
vmi=bytearray(108)
vmi[4:36]=b'S3K-C complete S/T/K save'.ljust(32,b'\0')
vmi[36:68]=b'S3K-C Dreamcast port'.ljust(32,b'\0')
now=datetime.datetime.now(datetime.timezone(datetime.timedelta(hours=1)))
struct.pack_into('<HBBBBBBHH',vmi,68,now.year,now.month,now.day,now.hour,now.minute,now.second,(now.weekday()+1)%7,0,1)
vmi[80:88]=b'S3KCSAVE'
vmi[88:100]=b'S3KC.SAV'.ljust(12,b'\0')
struct.pack_into('<HHI',vmi,100,0,0,len(package))
vmi[:4]=bytes(a&b for a,b in zip(vmi[80:84],b'SEGA'))
args.output.mkdir(parents=True,exist_ok=True)
(args.output/'S3KCSAVE.VMS').write_bytes(package)
(args.output/'S3KCSAVE.VMI').write_bytes(vmi)
# Independently validate the runtime's package offset, size and CRC rules.
check=bytearray(package[:128+512+1024]);stored=struct.unpack_from('<H',check,70)[0]
struct.pack_into('<H',check,70,0)
crc=0
for byte in check:
    tmp=(crc>>8)^byte;tmp^=tmp>>4
    crc=((crc<<8)^(tmp<<12)^(tmp<<5)^tmp)&65535
assert stored==crc
assert package[640:1664]==payload
assert len(vmi)==108 and len(package)==2048
assert vmi[88:100].rstrip(b'\0')==b'S3KC.SAV'
assert struct.unpack_from('<I',vmi,104)[0]==len(package)
report={'source_sram_sha256':hashlib.sha256(payload).hexdigest(),'source':str(args.sram.resolve()),'vmu_filename':'S3KC.SAV','blocks':4,'vms_bytes':len(package),'logical_bytes':1664,'payload_bytes':1024,'crc16':f'{stored:04x}','payload_byte_exact':True}
(args.output/'verification.json').write_text(json.dumps(report,indent=2))
print(json.dumps(report,indent=2))
