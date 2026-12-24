"""Build the offline converter against the installed KOS host codec.
Usage: python tools/build_music_codec.py [host-gcc] [KOS-root]
"""
import pathlib, shutil, subprocess, sys
root=pathlib.Path(__file__).resolve().parent.parent
cc=sys.argv[1] if len(sys.argv)>1 else shutil.which('gcc')
sdk=pathlib.Path(sys.argv[2]) if len(sys.argv)>2 else pathlib.Path('C:/DreamSDK/opt/toolchains/dc/kos')
obj=root/'hosttest/music_codec.o'
source=(sdk/'utils/wav2adpcm/wav2adpcm.c').read_text()
# The SDK decoder adds an optional high-pass postfilter not used by its encoder.
# Disable that postfilter in a disposable host reference; leave the SDK untouched.
postfilter='history = history * 254 / 256; // High pass'
assert source.count(postfilter)==1,'Review the installed codec before updating the reference'
temporary=root/'hosttest/music_codec_reference.c'
stateful=source[source.index('void pcm2adpcm('):source.index('\nvoid deinterleave(')]
stateful=stateful.replace('void pcm2adpcm(uint8_t *outbuffer, int16_t *buffer, size_t bytes)',
                        'void s3k_encode_state(uint8_t *outbuffer, int16_t *buffer, size_t bytes, int16_t *hist, int16_t *size)')
stateful=stateful.replace('int16_t step_size = 127;','int16_t step_size = *size;').replace('int16_t history = 0;','int16_t history = *hist;')
last=stateful.rfind('}')
stateful=stateful[:last]+'*hist = history; *size = step_size;\n'+stateful[last:]
reference='''
void s3k_reference_state(int16_t *out,uint8_t *src,size_t bytes,int16_t history,int16_t size) {
    for(size_t i=0;i<bytes*2;i++) {
        uint8_t nibble=(src[i/2]>>((i&1)*4))&15;
        out[i]=ymz_step(nibble,&history,&size);
    }
}
'''
temporary.write_text(source.replace(postfilter,'/* Raw codec verification: no high-pass postfilter. */')+'\n'+stateful+reference)
try:
    subprocess.run([cc,'-O2','-Dmain=kos_codec_main','-c',str(temporary),'-o',str(obj)],check=True)
finally:
    temporary.unlink()
subprocess.run([cc,'-O2','-std=gnu11',str(root/'tools/convert_music.c'),str(obj),'-lm','-o',str(root/'convert_music.exe')],check=True)
