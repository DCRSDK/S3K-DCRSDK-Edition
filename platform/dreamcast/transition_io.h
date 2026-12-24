#ifndef S3K_TRANSITION_IO_H
#define S3K_TRANSITION_IO_H
#include <stdint.h>
typedef struct {unsigned previous,held;} S3kTransitionIo;
static inline void s3k_transition_observe(S3kTransitionIo *g,unsigned mode){
 mode&=127u;
 if(g->previous==0x4cu&&(mode==8u||mode==12u))g->held=1;
 g->previous=mode;
}
static inline int s3k_transition_blank(const uint8_t *cram,unsigned display,const uint8_t *above){
 if(!display)return 1;
 for(unsigned i=0;i<128;i+=2){
  if(((cram[i]<<8)|cram[i+1])&0x0eeeu)return 0;
  if(above&&(((above[i]<<8)|above[i+1])&0x0eeeu))return 0;
 }
 return 1;
}
#endif
