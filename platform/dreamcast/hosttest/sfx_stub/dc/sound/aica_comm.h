#ifndef SFX_TEST_AICA_H
#define SFX_TEST_AICA_H
#include <stdint.h>
typedef struct {uint32_t size,cmd,timestamp,cmd_id;uint32_t cmd_data[];} aica_cmd_t;
typedef struct {uint32_t cmd,base,type,length,loop,loopstart,loopend,freq,vol,pan,pos,pad[5];} aica_channel_t;
#define AICA_CMDSTR_CHANNEL_SIZE ((sizeof(aica_cmd_t)+sizeof(aica_channel_t))/4)
#define AICA_CMDSTR_CHANNEL(T,C,D) uint32_t T[AICA_CMDSTR_CHANNEL_SIZE];aica_cmd_t *C=(aica_cmd_t *)T;aica_channel_t *D=(aica_channel_t *)C->cmd_data
#define AICA_CMD_CHAN 2
#define AICA_CH_CMD_UPDATE 3
#define AICA_CH_UPDATE_SET_VOL 0x2000
#endif
