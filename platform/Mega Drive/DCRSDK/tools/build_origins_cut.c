/* stdin: n frames of 80x80 bytes. Each cut into sprites of up to 4x4 tiles, fewest first. */
#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
typedef struct{int x,y,w,h;}R;
int main(void){
#ifdef _WIN32
    _setmode(_fileno(stdin),_O_BINARY);
#endif
static unsigned char a[6400];int f=0;
 while(fread(a,1,6400,stdin)==6400){int bestc=1<<30,bn=0,bt=0;R best[64];
  for(int oy=0;oy<8;oy++)for(int ox=0;ox<8;ox++){char g[11][11]={{0}};
   for(int y=0;y<80;y++)for(int x=0;x<80;x++)if(a[y*80+x])g[(y+oy)/8][(x+ox)/8]=1;
   for(int wi=0;wi<7;wi++){static const int W[]={1,2,3,4,6,10,40};char u[11][11];memcpy(u,g,121);R r[64];int n=0,t=0;
    for(;;){int bs=-1<<20;R b={0};int any=0;
     for(int y=0;y<11;y++)for(int x=0;x<11;x++)for(int h=1;h<=4&&y+h<=11;h++)for(int w=1;w<=4&&x+w<=11;w++){int c=0;for(int j=0;j<h;j++)for(int i=0;i<w;i++)c+=u[y+j][x+i]==1;if(!c)continue;any=1;
       int s=c*10-(w*h-c)*W[wi];if(s>bs){bs=s;b=(R){x,y,w,h};}}
     if(!any||n>=60)break;for(int j=0;j<b.h;j++)for(int i=0;i<b.w;i++)u[b.y+j][b.x+i]=0;r[n++]=b;t+=b.w*b.h;if(t>32)break;}
    if(t>32||n>=60)continue;int c=n*24+t;if(c<bestc){bestc=c;bn=n;bt=t;memcpy(best,r,sizeof r);for(int i=0;i<n;i++){best[i].x=best[i].x*8-ox;best[i].y=best[i].y*8-oy;}}}}
  if(bestc==1<<30){fprintf(stderr,"frame %d does not fit\n",f);return 1;}
  printf("%d",bn);for(int i=0;i<bn;i++)printf(" %d %d %d %d",best[i].x,best[i].y,best[i].w,best[i].h);puts("");f++;(void)bt;}
 return 0;}
