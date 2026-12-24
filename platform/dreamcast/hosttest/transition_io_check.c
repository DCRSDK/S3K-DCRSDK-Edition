#include <assert.h>
#include <string.h>
#include <stdio.h>
#include "../transition_io.h"
int main(void){
 S3kTransitionIo g={0};uint8_t palette[128]={0},above[128]={0};
 s3k_transition_observe(&g,8);assert(!g.held);
 s3k_transition_observe(&g,0x4c);s3k_transition_observe(&g,0x88);assert(g.held);
 palette[100]=0x0e;assert(!s3k_transition_blank(palette,64,NULL));
 s3k_transition_observe(&g,0x88);assert(g.held);
 memset(palette,0,sizeof palette);assert(s3k_transition_blank(palette,64,NULL));
 above[127]=0x0e;assert(!s3k_transition_blank(palette,64,above));
 assert(s3k_transition_blank(palette,0,above));g.held=0;
 s3k_transition_observe(&g,8);assert(!g.held);
 s3k_transition_observe(&g,0x4c);s3k_transition_observe(&g,0x0c);assert(g.held);
 puts("Transition I/O: menu exits defer through coloured frames, full CRAM/split checks, display-off and ordinary level entry OK");
}
