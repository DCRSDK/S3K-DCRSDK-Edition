"""Borrow the immutable embedded pool; do not duplicate it on the game heap."""
from pathlib import Path
p=Path(__file__).parent
s=(p/'build/sonic_sample_aica.c').read_text()
s='#include <stdio.h>\nextern const unsigned char *s3k_game_bank_pool(FILE *,size_t);\n'+s
old="""        fm_compressed_pool = malloc(bank.sample_bytes);
        ok = fm_compressed_pool != NULL;
        if (ok) {
            ok = fread(fm_compressed_pool, 1, bank.sample_bytes, file) == bank.sample_bytes;
        }"""
new="""        fm_compressed_pool = (uint8_t *)s3k_game_bank_pool(file,bank.sample_bytes);
        ok = fm_compressed_pool != NULL;"""
assert s.count(old)==1
s=s.replace(old,new)
s='#include "sample_bank.h"\nextern void s3k_game_borrow_metadata(ChaotixDcSampleBank *);\nextern void s3k_game_release_bank(ChaotixDcSampleBank *);\n'+s
assert s.count('s3k_audition_stage("bank metadata validated");')==1
s=s.replace('s3k_audition_stage("bank metadata validated");','s3k_game_borrow_metadata(&bank);\n    s3k_audition_stage("bank metadata validated; immutable metadata borrowed");')
assert s.count('chaotix_dc_sample_bank_destroy(&bank);')==1
s=s.replace('chaotix_dc_sample_bank_destroy(&bank);','s3k_game_release_bank(&bank);')

assert s.count('free(fm_compressed_pool);')==1
s=s.replace('free(fm_compressed_pool);','/* Embedded pool has executable lifetime; never free it. */')
s+='\nvoid s3k_game_aica_follow_dac(uint32_t total){\n static uint32_t previous;\n mutex_lock(&pending_lock);\n uint32_t delta=total-previous;previous=total;\n origin+=delta;last_stamp+=delta;\n mutex_unlock(&pending_lock);\n}\n'
(p/'build/game_sample_aica.c').write_text(s)
