#ifndef SONIC_DAC_STREAM_H
#define SONIC_DAC_STREAM_H
#include "sonic_dac.h"
bool sonic_dac_stream_begin(S3kSmps *);
bool sonic_dac_stream_start(void);
void sonic_dac_stream_end(void);
void sonic_dac_stream_report(void);
extern SonicDac sonic_dac;
#endif
