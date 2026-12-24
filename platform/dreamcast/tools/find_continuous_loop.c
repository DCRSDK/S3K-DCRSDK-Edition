#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <limits.h>
static int16_t data[2][320000];
static uint64_t score(int s,int e,int n,int step){uint64_t sum=0;for(int t=0;t<n;t++)for(int i=-256;i<256;i+=step){int d=data[t][s+i]-data[t][e+i];sum+=(int64_t)d*d;}return sum;}
int main(int c,char**v){if(c!=6)return 2;int n=atoi(v[3]),lo=atoi(v[4]),hi=atoi(v[5]);for(int t=0;t<n;t++){FILE*f=fopen(v[t+1],"rb");if(!f)return 2;fread(data[t],2,320000,f);fclose(f);}uint64_t best=UINT64_MAX;int bs=0,be=0;for(int s=lo;s<=hi;s+=32)for(int e=60000;e<=65472;e+=32){uint64_t q=score(s,e,n,4);if(q<best){best=q;bs=s;be=e;}}int ss=bs,ee=be;best=UINT64_MAX;for(int s=ss-32;s<=ss+32;s+=4)for(int e=ee-32;e<=ee+32&&e<=65472;e+=4){uint64_t q=score(s,e,n,1);if(q<best){best=q;bs=s;be=e;}}printf("%d %d %.6f\n",bs,be,(double)best/(512*n));return 0;}

