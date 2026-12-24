/* TONGARA-EXTRAS: the dcload build's files from the PC (make DCLOAD=1). Included by s3k_dreamcast.c alone; the disc's
 * build has none of it.
 *
 * dcload's own file calls hold every interrupt off until the PC has answered, so the picture and the effects would stop
 * at each read of a song. KallistiOS can send them through a socket instead (dcload_syscalls_net.c), and then only the
 * thread that reads waits. dcload_net_start() does what its INIT_NET does, but for the address: dcload has one already,
 * so the router is not asked for another (up to a minute's wait where nothing answers).
 *
 * KallistiOS asks once and waits for ever. One packet lost, or the cable out for a moment, and the song would stop and
 * the game with it. So its send() and recv() come through here (the Makefile's --wrap): what is lost is asked for again,
 * and a PC that is gone gives an error, which the game already knows how to take.
 *
 * What passes: the console asks (DCxx: DC03 is a read). For a read the PC sends LBIN (where, how much), PBIN (each piece)
 * and DBIN (all sent?), repeating LBIN and DBIN every 250 ms until each is answered; then RETV, once, the call's result. */
#include <kos/net.h>
#include <dc/dcload.h>
#include <dc/fs_dcload.h>
#include <dc/g2bus.h>
#include <dc/net/broadband_adapter.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <poll.h>
#define DCLOAD_CODE __attribute__((noinline,section(".text.dcload")))   /* apart from the game's own code, which stays where it was */
extern int net_dev_init(void);   /* (KallistiOS has it in no header) */

#ifndef PC_WAITS
#define PC_WAITS 1        /* TEST ONLY: every wait this many times as long, for an emulator that runs in bursts */
#endif
enum {
    PC_QUIET_MS=800*PC_WAITS,    /* nothing heard for this long: something was lost. (The PC repeats itself every 250; asked
                                    for something else while it still waits for a piece, dc-tool-ip can stop altogether) */
    PC_STEP_MS=40,
    PC_SETTLE_MS=600*PC_WAITS,   /* after a loss: this long without a word, and the PC has finished with the old call */
    PC_GONE=5                    /* this many quiet waits, 4 s, and the PC is gone: the songs have about 4 s in hand */
};
typedef struct {char id[4];uint32_t at,size,more;} PcPacket;   /* (all numbers in network order) */
static struct {
    union {PcPacket p;uint8_t b[320];} ask;size_t ask_len;     /* the call being made */
    uint32_t at,size;                                          /* where its data goes */
    int begun,pieces,whole;                                    /* LBIN heard; PBIN heard; all of it here */
    int quiet,gone,unsure;                                     /* waits with nothing heard; the PC not there; old answers may still come */
    int echo;                                                  /* an old call's LBINs, counted */
} pc;
ssize_t __real_send(int s,const void *b,size_t n,int flags);
ssize_t __real_recv(int s,void *b,size_t n,int flags);

/* With the cable out KallistiOS holds a sender until it is back in: so nothing is sent then, and it counts as lost. */
static DCLOAD_CODE ssize_t pc_send(int s,const void *b,size_t n,int flags) {
    if(net_default_dev&&!strcmp(net_default_dev->name,"bba")&&!(g2_read_16(0xa1001700+RT_MII_BMSR)&RT_MII_LINK)) return n;
    return __real_send(s,b,n,flags);
}
static DCLOAD_CODE int pc_is(const void *b,const char *id) {return !memcmp(b,id,4);}
/* 1: something came; 0: nothing in all that time; -1: the song it is for has been stopped. Waited for a little at a time:
   the thread that reads the songs feeds the sound chip too (music_stream.c). */
extern int s3k_music_stream_pc_wait(void);
static DCLOAD_CODE int pc_wait(int s,int ms) {
    struct pollfd p={.fd=s,.events=POLLRDNORM};
    for(;ms>0;ms-=PC_STEP_MS) {
        if(poll(&p,1,PC_STEP_MS)>0) return 1;
        if(s3k_music_stream_pc_wait()&&pc.quiet) return -1;
    }
    return 0;
}
/* The PC still at a call this side has given up: let it finish, and take none of its data. */
static DCLOAD_CODE void pc_refuse(int s,PcPacket *k) {
    if(pc_is(k->id,"LBIN")&&!(pc.echo++&1)) {pc_send(s,k,12,0);return;}   /* (it may be waiting for either answer: each in turn) */
    if(pc_is(k->id,"LBIN")||pc_is(k->id,"DBIN")) {memcpy(k->id,"DBIN",4);k->at=k->size=0;pc_send(s,k,12,0);}
}
DCLOAD_CODE __attribute__((used)) ssize_t __wrap_send(int s,const void *b,size_t n,int flags) {
    /* KallistiOS prints "link lost" from the interrupt, and would wait there for the PC's answer with everything stopped,
       for ever: from an interrupt nothing is said to the PC, and the answer is made here. */
    if(irq_inside_int()) return n;
    if(n<8) return pc_send(s,b,n,flags);
    if(n==12&&pc_is(b,"DBIN")&&!((const PcPacket *)b)->size) pc.whole=1;
    if(((const char *)b)[0]=='D'&&((const char *)b)[1]!='B') {   /* a new call */
        if(pc.unsure) {
            static uint8_t old[1514];
            while(pc_wait(s,PC_SETTLE_MS)>0) if(__real_recv(s,old,sizeof old,MSG_DONTWAIT)>=12) pc_refuse(s,(PcPacket *)old);
            pc.unsure=0;
        }
        pc.ask_len=n<sizeof pc.ask?n:sizeof pc.ask;memcpy(pc.ask.b,b,pc.ask_len);
        pc.begun=pc.pieces=pc.whole=pc.quiet=pc.echo=0;
    }
    return pc_send(s,b,n,flags);
}
static DCLOAD_CODE ssize_t pc_result(void *b,uint32_t value) {   /* the call's result, made here; the PC's own may yet come */
    PcPacket *k=b;
    memcpy(k->id,"RETV",4);k->at=k->size=value;pc.unsure=1;
    return 12;
}
DCLOAD_CODE __attribute__((used)) ssize_t __wrap_recv(int s,void *b,size_t n,int flags) {
    PcPacket *k=b;
    if(irq_inside_int()) {memcpy(k->id,"RETV",4);k->at=k->size=0;return 12;}
    const int read=pc_is(pc.ask.p.id,"DC03")&&pc.ask.p.more;
    const int counted=read||pc_is(pc.ask.p.id,"DC02")||pc_is(pc.ask.p.id,"DD02");   /* its result is how much it was asked for */
    for(;;) {
        const int came=pc_wait(s,PC_QUIET_MS);
        if(came<0) return pc_result(b,0xffffffffu);
        if(came) {
            ssize_t got=__real_recv(s,b,n,flags|MSG_DONTWAIT);
            if(got<8) continue;
            pc.quiet=pc.gone=0;
            if(pc_is(k->id,"LBIN")) {
                if(read&&(k->at!=pc.ask.p.size||k->size!=pc.ask.p.more)&&!pc.pieces) {pc_refuse(s,k);continue;}
                if(pc.pieces) memcpy(k->id,"DBIN",4);   /* again, after its pieces: it wants to hear what is missing, not to start over */
                else {pc.begun=1;pc.at=ntohl(k->at);pc.size=ntohl(k->size);}
            }
            else if(pc_is(k->id,"PBIN")) {
                uint32_t at=ntohl(k->at),size=ntohl(k->size);
                if(!pc.begun||at<pc.at||size>pc.size||at-pc.at>pc.size-size) continue;
                pc.pieces=1;
            }
            else if(pc_is(k->id,"DBIN")) {if(!pc.begun) {pc_refuse(s,k);continue;}}
            else if(pc_is(k->id,"RETV")&&read&&!pc.whole) {
                /* the answer to the question below: the PC never heard of this read. Ask again. */
                pc_send(s,pc.ask.b,pc.ask_len,0);continue;
            }
            return got;
        }
        if(pc.whole&&counted) return pc_result(b,pc.ask.p.more);   /* all here, only its result lost */
        if(pc.whole&&pc_is(pc.ask.p.id,"DC18")) return pc_result(b,htonl(1));   /* a folder's next name: here as well */
        if(pc.gone||++pc.quiet>=PC_GONE) {pc.gone=1;return pc_result(b,0xffffffffu);}
        if(pc.begun&&!pc.whole) continue;                           /* (the PC repeats itself until it is answered) */
        pc.unsure=1;
        if(read) {
            /* Lost, or only slow? A read asked for twice would be read twice. So first a question that changes nothing,
               where the file is at: its answer comes after the read's own if there was one. */
            PcPacket q={{'D','C','1','1'},pc.ask.p.at,0,htonl(SEEK_CUR)};
            pc_send(s,&q,sizeof q,0);
        }
        else {pc.begun=pc.pieces=pc.whole=0;pc_send(s,pc.ask.b,pc.ask_len,0);}
    }
}

static int dcload_net_on;
static DCLOAD_CODE void dcload_net_start(void) {
    if(dcload_type!=DCLOAD_TYPE_IP) return;
    uint32_t tool_ip,tool_port,ip=dcload_gethostinfo(&tool_ip,&tool_port);
    dbgio_disable();   /* (dcload's own printing uses the adapter, which is KallistiOS's from here on) */
    eth_init();
    if(net_dev_init()<0) return;
    net_ipv4_parse_address(ip,net_default_dev->ip_addr);
    if(net_init(0)<0||dcload_syscall_net_init()<0) return;
    dcload_net_on=1;dbgio_enable();
    dbgio_printf("S3K-C: files from the PC through the network, %u.%u.%u.%u\n",net_default_dev->ip_addr[0],
                 net_default_dev->ip_addr[1],net_default_dev->ip_addr[2],net_default_dev->ip_addr[3]);
}
static DCLOAD_CODE void dcload_net_end(void) {   /* the adapter back to dcload */
    if(!dcload_net_on) return;
    dbgio_disable();dcload_syscall_net_shutdown();net_shutdown();eth_shutdown();
}
/* Every read costs about 30 ms, however short: a file opened to be read is read whole, not 1 KB at a time
   (the Makefile sends the C library's fopen here). */
FILE *__real_fopen(const char *path,const char *mode);
DCLOAD_CODE __attribute__((used)) FILE *__wrap_fopen(const char *path,const char *mode) {
    FILE *f=__real_fopen(path,mode);
    if(f&&mode[0]=='r') setvbuf(f,NULL,_IONBF,0);
    return f;
}
