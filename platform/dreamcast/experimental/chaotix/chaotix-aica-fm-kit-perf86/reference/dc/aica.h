#ifndef CHAOTIX_DC_AICA_H
#define CHAOTIX_DC_AICA_H
#include "audio.h"
bool chaotix_dc_aica_begin(const ChaotixPcmBank *bank);
bool chaotix_dc_aica_write(const int16_t (*samples)[2], unsigned count);
void chaotix_dc_aica_report(void);
void chaotix_dc_aica_begin_load(void);
void chaotix_dc_aica_end(void);
#endif
