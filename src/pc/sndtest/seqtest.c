/* Synthetic public-format SEQ/SEP and VH vectors, never extracted game bytes. Timing expectations integrate the
 * score's rational seconds independently, then round to the first nominal sound tick. Register vectors inspect the
 * HLE and the SPU's keyed state. S2 will measure the explicitly assumed controls/repeats/gain/tuning choices. */
#include "psyq/libsnd.h"
#include "../psyq/libsnd_seq.h"
#include "runtime.h"
#include "snd.h"
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

void pc_sndtest_eq(int64_t got, int64_t want, const char *what, int line);
#define EQ(g,w) pc_sndtest_eq((int64_t)(g),(int64_t)(w),#g,__LINE__)
#define AT 0x150000u
#define BANK 0x100000u
static void big(u8 *p, u32 value, int size) { while (size) { p[--size] = value; value >>= 8; } }
static void little(u8 *p, u32 value, int size) { while (size--) { *p++ = value; value >>= 8; } }
static u32 seq(u32 at, const u8 *events, u32 size, int resolution, int tempo) {
    u8 *p = ps1ram + at;
    /* PS1-layout: SEQ version +4, resolution +8, tempo +10, meter +13/+14, events +15. */
    memcpy(p, "pQES", 4); big(p+4,1,4); big(p+8,resolution,2); big(p+10,tempo,3); p[13]=4;p[14]=2;
    memcpy(p+15,events,size);
    return 15+size;
}
static u32 sep(u32 at, const u8 *events, u32 size, int count) {
    u8 *p = ps1ram + at;
    int i;
    memcpy(p,"pQES\0\0",6);
    for (i=0;i<count;i++) {
        /* PS1-layout: SEP record +6+i*(13+size), id +0, resolution +2, tempo +4, meter +7/+8,
         * size +9, events +13. */
        u8 *r=p+6+i*(13+size);
        big(r,i,2);big(r+2,60,2);big(r+4,1000000,3);r[7]=4;r[8]=2;big(r+9,size,4);
        memcpy(r+13,events,size);
    }
    return 6+count*(13+size);
}
static const u8 short_events[]={0,0x90,60,127,2,60,0,2,0xFF,0x2F,0};
static const u8 long_events[]={0,0xC0,5,0,0x90,60,127,2,72,127,0,47,127,1,60,0,
    0,0xB0,7,64,0,10,0,1,0xE0,127,127,1,0xFF,0x51,7,0xA1,0x20,
    2,0x51,3,0xD0,0x90,4,0x2F,0};
static void bank(void) {
    u8 *h=ps1ram+BANK,*p,*t;
    /* Two packed blocks: MIDI programs 0 and 5. Three samples, 64 bytes each. */
    memset(h,0,0xE20);
    /* PS1-layout: VH size +12, program/VAG counts +18/+22, gains +24/+25, programs +0x20,
     * packed tones +0x820/+0xA20, VAG sizes +0xC20; program count/volume/pan +0/+1/+4;
     * tone gain/pan/centre/fine/keys +2..+7, bends +12/+13, ADSR +16/+18, VAG +22.
     * The +0x20..+0xC20 range is overwritten after open to test retained metadata. */
    memcpy(h,"pBAV",4);little(h+12,0xE20+192,4);little(h+18,2,2);little(h+22,3,2);h[24]=127;h[25]=64;
    p=h+0x20;p[0]=1;p[1]=127;p[4]=64;
    p+=5*16;p[0]=2;p[1]=127;p[4]=64;
    t=h+0x820;t[2]=127;t[3]=64;t[4]=60;t[6]=0;t[7]=127;t[12]=2;t[13]=12;little(t+22,1,2);
    t=h+0xA20;memcpy(t,h+0x820,32);t[6]=48;t[7]=60;little(t+16,0x1234,2);little(t+18,0x4321,2);little(t+22,2,2);
    t+=32;memcpy(t,h+0xA20,32);t[4]=72;t[5]=64;t[6]=61;t[7]=72;little(t+22,3,2);
    little(h+0xC20+2,8,2);little(h+0xC20+4,8,2);little(h+0xC20+6,8,2);
    EQ(SsVabOpenHeadSticky(h,0,0x2000),0);
    /* Changes after open must not change the copied program/tone data. */
    memset(h+0x20,0xA5,0xC00);
    SsSetReservedVoice(3);
}
static struct Seen {int a,s;u32 tick;u8 status,key,value;} seen[256];
static int nseen;
static void observe(int a,int s,u32 tick,u8 status,u8 key,u8 value) {
    if(nseen<256)seen[nseen]=(struct Seen){a,s,tick,status,key,value};
    nseen++;
}
static void setup(void) {pc_snd_reset();pc_spu_reset();SsSetTableSize(NULL,4,4);nseen=0;pc_snd_seq_observe(observe);}
static void ticks(int n) {while(n--)pc_snd_seq_tick();}

static void timing_and_voices(void) {
    PcSpuVoice p;
    PcSndTone t;
    int i;
    /* Score times in quarter-note fractions; tempo changes after event 8 and event 9. */
    const int delta[]={0,0,2,0,1,0,0,1,1,2,4};
    const int tempos[]={1000000,500000,250000};
    const int statuses[]={0xC0,0x90,0x90,0x90,0x90,0xB0,0xB0,0xE0,0xFF,0xFF,0xFF};
    const int keys[]={5,60,72,47,60,7,10,127,0x51,0x51,0x2F};
    int tempo=0;
    double seconds=0;
    setup();bank();seq(AT,long_events,sizeof(long_events),60,1000000);
    EQ(SsIsEos(0,0),0);EQ(SsSeqOpen(AT,0),0);EQ(SsIsEos(0,0),0);
    SsSeqPlay(0,1,1);EQ(SsIsEos(0,0),1);EQ(nseen,0);
    ticks(1);EQ(nseen,2);EQ(pc_snd_seq_voice(0,&p),1);EQ(p.start,0x2040);EQ(p.pitch,4096);
    EQ(p.adsr1,0x1234);EQ(p.adsr2,0x4321);EQ(p.vol_l,16383);EQ(p.vol_r,16383);
    EQ(pc_spu_voice_state(0).phase,PC_SPU_PHASE_ATTACK);EQ(pc_spu_voice_state(0).current,0x2040);
    ticks(1);EQ(nseen,4);EQ(pc_snd_seq_voice(1,&p),1);EQ(p.start,0x2080);
    EQ(p.pitch,llround(4096*pow(2,-0.5/12)));EQ(pc_snd_seq_voice(2,&p),0); /* outside range */
    ticks(1);EQ(pc_snd_seq_voice(0,&p),0);EQ(pc_spu_voice_state(0).phase,PC_SPU_PHASE_RELEASE);
    EQ(pc_snd_seq_voice(1,&p),1);EQ(p.vol_l,llround(16383.0*64/127));EQ(p.vol_r,0);
    ticks(1);EQ(pc_snd_seq_voice(1,&p),1);EQ(p.pitch,llround(4096*pow(2,11.5/12)));
    func_80070634(0,127,127);ticks(3);EQ(SsIsEos(0,0),0);EQ(nseen,11);EQ(pc_snd_seq_event_count(0,0),11);
    EQ(pc_snd_seq_voice(1,&p),0);
    for(i=0;i<11;i++) {
        int expected;
        seconds += delta[i]*(tempos[tempo]/1000000.0)/60;
        expected=(int)ceil(seconds*60-1e-9);if(expected<1)expected=1;
        EQ(seen[i].tick,expected);EQ(seen[i].a,0);EQ(seen[i].s,0);
        EQ(seen[i].status,statuses[i]);EQ(seen[i].key,keys[i]);
        if(i==8)tempo=1;
        if(i==9)tempo=2;
    }
    EQ(pc_snd_bank_tone(0,5,1,&t),1);EQ(t.vag,3);EQ(pc_snd_bank_tone(0,4,0,&t),0);
    EQ(pc_snd_record(PC_SND_SsUtGetVagAddr)->calls,2);
}
static void pitches_ranges_controls(void) {
    /* Low and high key edges, one outside each side, flat/sharp octaves, signed bend endpoints. */
    static const u8 e[]={0,0xC0,5,0,0x90,48,127,0,60,127,0,61,127,0,72,127,0,73,127,0,47,127,
        2,0xB0,10,127,0,7,0,1,0xE0,0,0,1,0x80,48,64,0,60,64,0,61,64,0,72,64,1,0xFF,0x2F,0};
    PcSpuVoice p;
    int i;
    setup();bank();SsSetReservedVoice(4);seq(AT,e,sizeof(e),60,1000000);
    EQ(SsSeqOpen(AT,0),0);SsSeqPlay(0,1,1);ticks(1);
    for(i=0;i<4;i++)EQ(pc_snd_seq_voice(i,&p),1);
    EQ(pc_snd_seq_voice(4,&p),0);EQ(pc_snd_seq_voice(0,&p),1);EQ(p.pitch,2048);
    EQ(pc_snd_seq_voice(1,&p),1);EQ(p.pitch,4096);
    EQ(pc_snd_seq_voice(2,&p),1);EQ(p.pitch,llround(4096*pow(2,-11.5/12)));
    ticks(1);EQ(pc_snd_seq_voice(0,&p),1);EQ(p.vol_l,0);EQ(p.vol_r,0);
    ticks(1);EQ(pc_snd_seq_voice(1,&p),1);EQ(p.pitch,llround(4096*pow(2,-2.0/12)));
    ticks(1);for(i=0;i<4;i++)EQ(pc_snd_seq_voice(i,&p),0);
    ticks(1);EQ(SsIsEos(0,0),0);
    /* Live pan and sequence stereo gains, no other attenuation. */
    setup();bank();seq(AT,short_events,sizeof(short_events),60,1000000);EQ(SsSeqOpen(AT,0),0);SsSeqPlay(0,1,1);ticks(1);
    func_80070694(0,0,0,64);EQ(pc_snd_seq_voice(0,&p),1);EQ(p.vol_l,0);EQ(p.vol_r,llround(16383.0*64/127));
    /* No reservation drops notes; a full reservation steals (S11 rule 3 [A]: the new note of equal priority takes the oldest), and
     * an off of a key the voice no longer plays leaves it alone. */
    {
        static const u8 full[]={0,0x90,60,127,0,61,127,2,60,0,0,62,127,2,0xFF,0x2F,0};
        setup();bank();SsSetReservedVoice(0);seq(AT,full,sizeof(full),60,1000000);
        EQ(SsSeqOpen(AT,0),0);SsSeqPlay(0,1,1);ticks(1);EQ(pc_snd_seq_voice(0,&p),0);
        SsSetReservedVoice(1);SsSeqPlay(0,1,1);ticks(1);EQ(pc_snd_seq_voice(0,&p),1);EQ(p.pitch,llround(4096*pow(2,1.0/12)));
        EQ(pc_snd_seq_voice(1,&p),0);ticks(1);EQ(pc_snd_seq_voice(0,&p),1);
        EQ(p.pitch,llround(4096*pow(2,2.0/12)));
    }
}
static void controls_repeats_sep(void) {
    PcSpuVoice p;
    int i;
    setup();bank();sep(AT,short_events,sizeof(short_events),3);
    EQ(SsSepOpen(AT,0,3),0);EQ(SsSeqOpen(AT,0),-1);SsSepPlay(0,0,1,2);SsSepPlay(0,1,1,1);SsSepPlay(0,2,1,0);
    ticks(1);EQ(nseen,3);for(i=0;i<3;i++){EQ(seen[i].s,i);EQ(seen[i].tick,1);}
    SsSepPlay(0,0,0,2);EQ(SsIsEos(0,0),0);EQ(pc_snd_seq_voice(0,&p),0);
    ticks(2);EQ(pc_snd_seq_event_count(0,0),1);SsSepPlay(0,0,1,2);ticks(1);EQ(pc_snd_seq_event_count(0,0),2);
    EQ(SsIsEos(0,1),0);ticks(2);EQ(SsIsEos(0,0),1);ticks(4);EQ(SsIsEos(0,0),0);
    EQ(pc_snd_seq_event_count(0,0),6);EQ(SsIsEos(0,2),1);
    _SsSndPlay_8007013c(0,2);EQ(SsIsEos(0,2),0);SsSepPlay(0,2,1,1);ticks(1);EQ(pc_snd_seq_event_count(0,2),1);
    func_80070114(0);for(i=0;i<3;i++)EQ(SsIsEos(0,i),0);
    EQ(pc_snd_seq_open(0),1);SsSepClose(0);EQ(pc_snd_seq_open(0),0);EQ(SsIsEos(0,2),0);
    EQ(SsSepOpen(AT,0,3),0);SsSepPlay(0,3,1,1);EQ(SsIsEos(0,3),0);SsSeqClose(0);EQ(pc_snd_seq_open(0),0);
    /* Phrase loops are distinct from API repeats. CC99 20/30, CC6 2 gives two extra phrase traversals [A]. */
    {
        static const u8 loop[]={0,0xB0,99,20,0,6,2,1,0x90,60,127,1,60,0,0,0xB0,99,30,1,0xFF,0x2F,0};
        setup();seq(AT,loop,sizeof(loop),60,1000000);EQ(SsSeqOpen(AT,0),0);SsSeqPlay(0,1,1);ticks(7);
        EQ(SsIsEos(0,0),0);EQ(pc_snd_seq_event_count(0,0),12);
        for(i=0;i<3;i++){EQ(seen[2+3*i].tick,1+2*i);EQ(seen[2+3*i].status,0x90);}
    }
}
static void bounds_and_allocator(void) {
    u8 original[256];
    u32 n,i;
    setup();n=seq(AT,long_events,sizeof(long_events),60,1000000);memcpy(original,ps1ram+AT,n);
    for(i=0;i<n;i++) {EQ(pc_snd_seq_open_sized(AT,i,0,1,0),-1);EQ(pc_snd_seq_open(0),0);}
    EQ(pc_snd_seq_open_sized(AT,n,0,1,0),0);SsSeqClose(0);
    n=sep(AT,short_events,sizeof(short_events),3);memcpy(original,ps1ram+AT,n);
    for(i=0;i<n;i++)EQ(pc_snd_seq_open_sized(AT,i,0,3,1),-1);
    EQ(pc_snd_seq_open_sized(AT,n,0,3,1),0);SsSepClose(0);
    /* Corrupt signature, version, id, resolution, tempo, meter and record extent. */
    {const int bad[]={0,4,6,8,9,10,11,12,13,14,15,16,17,18};
     for(i=0;i<sizeof(bad)/sizeof(*bad);i++){
        memcpy(ps1ram+AT,original,n);
        if(bad[i]==8||bad[i]==9)memset(ps1ram+AT+8,0,2);
        else if(bad[i]>=10&&bad[i]<=12)memset(ps1ram+AT+10,0,3);
        else ps1ram[AT+bad[i]]=bad[i]==13?0:255;
        EQ(pc_snd_seq_open_sized(AT,n,0,3,1),-1);
     }}
    /* Invalid or incomplete VLQ/status/data/meta, extra bytes after SEP EOT, zero tempo. */
    {static const u8 bad[][8]={{128,128,128,128},{0,60,0},{0,0x90,128,1},{0,0xF1,0},
       {0,0xFF,0x51,0,0,0},{0,0xFF,0x2F,1,0},{0,0xFF,0x2F,0,0},{0,0x90,60},{0,0xFF,1,128}};
     const int sizes[]={4,3,4,3,6,5,5,3,4};
     for(i=0;i<sizeof(sizes)/sizeof(*sizes);i++) {n=sep(AT,bad[i],sizes[i],1);EQ(pc_snd_seq_open_sized(AT,n,0,1,1),-1);}}
    n=seq(AT,short_events,sizeof(short_events),60,1000000);
    EQ(SsSeqOpen(PS1_KSEG0_BASE|AT,0),0);SsSeqClose(0);
    EQ(SsSeqOpen(PS1_KSEG1_BASE|AT,0),0);SsSeqClose(0);
    EQ(pc_snd_seq_open_sized(PS1_RAM_SIZE-2,20,0,1,0),-1);EQ(SsSeqOpen(0x40000000u,0),-1);
    EQ(SsSeqOpen(AT,-1),-1);EQ(SsSeqOpen(AT,16),-1);EQ(SsSepOpen(AT,0,0),-1);
    for(i=0;i<4;i++)EQ(SsSeqOpen(AT,0),i);
    EQ(SsSeqOpen(AT,0),-1);
    SsSeqClose(1);EQ(SsSeqOpen(AT,0),1);SsSeqPlay(3,1,1);
    SsSetTableSize(NULL,0,0);EQ(SsSeqOpen(AT,0),-1);ticks(4);EQ(pc_snd_seq_event_count(3,0),3);
    SsSetTableSize(NULL,4,4);SsSeqClose(0);SsSeqClose(1);SsSeqClose(2);SsSeqClose(3);
    /* Every truncated prefix placed flush against the actual RAM end also fails the game-facing API. */
    memcpy(original,ps1ram+AT,n);
    for(i=1;i<n;i++) {memcpy(ps1ram+PS1_RAM_SIZE-i,original,i);EQ(SsSeqOpen(PS1_RAM_SIZE-i,0),-1);}
    /* Live mutation after validation fails without a read outside the stored event extent. */
    memcpy(ps1ram+AT,original,n);EQ(SsSeqOpen(AT,0),0);SsSeqPlay(0,1,1);ps1ram[AT+20]=0xF1;ticks(1);EQ(SsIsEos(0,0),0);
    SsSeqClose(0);memcpy(ps1ram+AT,original,n);EQ(SsSeqOpen(AT,0),0);
    ps1ram[AT+16]=0xF1;SsSeqPlay(0,1,1);EQ(SsIsEos(0,0),0);
}

/* [A] One shared table, clamped to 32 accesses and 32 sequences per access. Changing limits
 * restricts new opens; existing accesses survive. S2 will measure these API assumptions. */
static void table_limits_and_reset(void) {
    int i, j;
    pc_snd_reset();
    sep(AT,short_events,sizeof(short_events),32);
    EQ(pc_snd_seq_table_max(),0);EQ(SsSepOpen(AT,0,1),-1);
    SsSetTableSize(NULL,99,99);EQ(pc_snd_seq_table_max(),32);
    EQ(SsSepOpen(AT,0,32),0);
    SsSepPlay(0,31,1,1);EQ(SsIsEos(0,31),1);ticks(1);EQ(pc_snd_seq_event_count(0,31),1);
    SsSetTableSize(NULL,-3,4);EQ(pc_snd_seq_table_max(),0);
    EQ(pc_snd_seq_open(0),1);EQ(SsIsEos(0,31),1);EQ(SsSepOpen(AT,0,1),-1);
    SsSetTableSize(NULL,32,-3);EQ(SsSepOpen(AT,0,1),-1);
    SsSepClose(0);
    SsSetTableSize(NULL,32,32);
    for(i=0;i<32;i++)EQ(SsSepOpen(AT,0,1),i);
    EQ(SsSepOpen(AT,0,1),-1);EQ(SsSepOpen(AT,0,1),-1);
    pc_snd_reset();
    EQ(pc_snd_seq_table_max(),0);EQ(pc_snd_seq_event_count(0,31),0);
    for(i=0;i<32;i++) {EQ(pc_snd_seq_open(i),0);EQ(pc_snd_seq_event_count(i,0),0);}
    for(i=0;i<PC_SND_COUNT;i++) {
        EQ(pc_snd_record(i)->calls,0);
        for(j=0;j<4;j++)EQ(pc_snd_record(i)->arg[j],0);
    }
    EQ(SsSepOpen(AT,0,1),-1);
    SsSetTableSize(NULL,4,4);EQ(SsSepOpen(AT,0,1),0);EQ(SsIsEos(0,0),0);
}

static void invalid_ids_and_modes(void) {
    const int invalid[]={-1,32,99};
    int i, status, negative_access_exited_cleanly;
    pid_t child, waited;
    setup();sep(AT,short_events,sizeof(short_events),2);EQ(SsSepOpen(AT,0,2),0);
    /* Probe the full signed access range in a child: a missing lower bound may fault, and that
     * must become a named failed check instead of taking down the rest of the synthetic suite. */
    child=fork();EQ(child>=0,1);
    if(child==0) {
        SsSepPlay(INT16_MIN,0,1,1);
        _SsSndPlay_8007013c(INT16_MIN,0);
        _exit(SsIsEos(INT16_MIN,0)!=0);
    }
    if(child<0)return;
    waited=waitpid(child,&status,0);EQ(waited,child);
    if(waited!=child)return;
    negative_access_exited_cleanly=WIFEXITED(status)&&WEXITSTATUS(status)==0;
    EQ(negative_access_exited_cleanly,1);
    if(!negative_access_exited_cleanly)return;
    SsSepPlay(0,0,1,1);ticks(1);EQ(pc_snd_seq_event_count(0,0),1);
    /* Mode 2 must neither start a stopped track nor rewind a playing or paused cursor. */
    SsSepPlay(0,1,2,1);EQ(SsIsEos(0,1),0);
    SsSepPlay(0,0,2,1);EQ(SsIsEos(0,0),1);EQ(pc_snd_seq_event_count(0,0),1);
    SsSepPlay(0,0,0,1);SsSepPlay(0,0,2,1);EQ(SsIsEos(0,0),0);
    EQ(pc_snd_seq_event_count(0,0),1);SsSepPlay(0,0,1,1);
    for(i=0;i<3;i++) {
        int a=invalid[i];
        SsSepPlay(a,0,1,1);EQ(SsIsEos(a,0),0);
        SsSeqPlay(a,1,1);_SsSndPlay_8007013c(a,0);func_80070114(a);
        SsSepClose(a);SsSeqClose(a);EQ(pc_snd_seq_open(a),0);
        SsSepPlay(0,a,1,1);EQ(SsIsEos(0,a),0);_SsSndPlay_8007013c(0,a);
        EQ(pc_snd_seq_open(0),1);EQ(SsIsEos(0,0),1);EQ(pc_snd_seq_event_count(0,0),1);
    }
    /* Never opened, then closed twice: neither operation disturbs access 0. */
    SsSepPlay(1,0,1,1);_SsSndPlay_8007013c(1,0);func_80070114(1);
    SsSepClose(1);SsSeqClose(1);EQ(SsIsEos(1,0),0);EQ(SsIsEos(0,0),1);
    EQ(SsSepOpen(AT,0,2),1);SsSepPlay(1,0,1,1);SsSepClose(1);SsSepClose(1);
    SsSeqClose(1);EQ(pc_snd_seq_open(1),0);EQ(SsIsEos(0,0),1);
    ticks(1);EQ(pc_snd_seq_event_count(0,0),2);
}

/* The S2 comparison surface retains raw scalar arguments, including unused zero slots.
 * Check counts as well as values so a missing or duplicated boundary record is visible. */
static void record_is(PcSndFn fn, int calls, s32 a, s32 b, s32 c, s32 d) {
    const PcSndRecord *r=pc_snd_record(fn);
    const s32 want[]={a,b,c,d};
    char label[96];
    int i;
    snprintf(label,sizeof(label),"%s record calls",pc_snd_name(fn));
    pc_sndtest_eq(r->calls,calls,label,__LINE__);
    for(i=0;i<4;i++) {
        snprintf(label,sizeof(label),"%s record arg[%d]",pc_snd_name(fn),i);
        pc_sndtest_eq(r->arg[i],want[i],label,__LINE__);
    }
}
static void api_records(void) {
    setup();sep(AT,short_events,sizeof(short_events),2);
    EQ(SsSepOpen(AT,4,2),0);record_is(PC_SND_SsSepOpen,1,AT,4,2,0);
    SsSepPlay(0,1,1,2);record_is(PC_SND_SsSepPlay,1,0,1,1,2);
    EQ(SsIsEos(0,1),1);record_is(PC_SND_SsIsEos,1,0,1,0,0);
    func_80070694(0,1,100,101);record_is(PC_SND_func_80070694,1,0,1,100,101);
    func_80070694(3,1,127,32);record_is(PC_SND_func_80070694,2,3,1,127,32);
    func_80070634(2,48,49);record_is(PC_SND_func_80070634,1,2,48,49,0);
    SsSetMono();record_is(PC_SND_SsSetMono,1,0,0,0,0);
    EQ(SsIsEos(0,1),1);EQ(pc_snd_seq_open(2),0);EQ(pc_snd_seq_open(3),0);
    _SsSndPlay_8007013c(0,1);record_is(PC_SND__SsSndPlay_8007013c,1,0,1,0,0);
    EQ(SsIsEos(0,1),0);
    SsSepPlay(0,1,1,1);func_80070114(0);record_is(PC_SND_func_80070114,1,0,0,0,0);
    EQ(SsIsEos(0,1),0);
    SsSepClose(0);SsSepClose(7);record_is(PC_SND_SsSepClose,2,7,0,0,0);
    EQ(SsSepOpen(AT,3,2),0);SsSeqClose(0);SsSeqClose(-1);record_is(PC_SND_SsSeqClose,2,-1,0,0,0);
    seq(AT,short_events,sizeof(short_events),60,1000000);
    EQ(SsSeqOpen(AT,5),0);record_is(PC_SND_SsSeqOpen,1,AT,5,0,0);
    SsSeqPlay(0,1,3);record_is(PC_SND_SsSeqPlay,1,0,1,3,0);
}

static void global_event_cap(void) {
    static u8 events[3*40000+4];
    int i, a, s;
    /* Four tracks each contain 40,000 zero-delta program changes and EOT. Their 160,004
     * dispatches need three hooks at the documented global limit of 65,536 per hook.
     * The next hook starts past the capped track, crossing accesses and then wrapping. */
    for(i=0;i<40000;i++) {events[3*i]=0;events[3*i+1]=0xC0;events[3*i+2]=0;}
    memcpy(events+3*40000,"\0\xFF\x2F\0",4);
    setup();sep(AT,events,sizeof(events),2);
    for(a=0;a<2;a++) {
        EQ(SsSepOpen(AT,0,2),a);
        for(s=0;s<2;s++)SsSepPlay(a,s,1,1);
    }
    ticks(1);EQ(nseen,65536);
    EQ(pc_snd_seq_event_count(0,0),40001);EQ(pc_snd_seq_event_count(0,1),25535);
    EQ(pc_snd_seq_event_count(1,0),0);EQ(pc_snd_seq_event_count(1,1),0);
    ticks(1);EQ(nseen,131072);
    EQ(pc_snd_seq_event_count(0,1),25535);EQ(pc_snd_seq_event_count(1,0),40001);
    EQ(pc_snd_seq_event_count(1,1),25535);
    ticks(1);EQ(nseen,160004);
    for(a=0;a<2;a++)for(s=0;s<2;s++) {
        EQ(pc_snd_seq_event_count(a,s),40001);EQ(SsIsEos(a,s),0);
    }
}
static void event_cap_fairness(void) {
    static const u8 loop[]={0,0xB0,99,20,0,0xB0,6,127,0,0xB0,99,30,0,0xFF,0x2F,0};
    static const u8 normal[]={0,0xC0,1,1,0xC0,2,1,0xC0,3,1,0xC0,4,0,0xFF,0x2F,0};
    int reset;
    /* CC99/20 and CC6/127 make CC99/30 loop forever at delta zero. The other two
     * tracks have program changes at score times 0,1,2,3 and EOT at 3; resolution
     * 60 and tempo 1,000,000 make one delta unit one tick. They lose tick 1 to the
     * cap, then dispatch 2,1,2 events on ticks 2,3,4 despite the continuing loop.
     * Repeat after reset while the round-robin cursor is past the loop track. */
    for(reset=0;reset<2;reset++) {
        setup();sep(AT,loop,sizeof(loop),2);
        /* PS1-layout: second SEP payload follows the first record and its own 13-byte header. */
        memcpy(ps1ram+AT+6+13+sizeof(loop)+13,normal,sizeof(normal));
        seq(AT+0x1000,normal,sizeof(normal),60,1000000);
        EQ(SsSepOpen(AT,0,2),0);EQ(SsSeqOpen(AT+0x1000,0),1);
        SsSepPlay(0,0,1,1);SsSepPlay(0,1,1,1);SsSeqPlay(1,1,1);
        ticks(1);EQ(nseen,65536);EQ(pc_snd_seq_event_count(0,0),65536);
        EQ(pc_snd_seq_event_count(0,1),0);EQ(pc_snd_seq_event_count(1,0),0);
        ticks(1);EQ(nseen,131072);EQ(pc_snd_seq_event_count(0,0),131068);
        EQ(pc_snd_seq_event_count(0,1),2);EQ(pc_snd_seq_event_count(1,0),2);
        ticks(1);EQ(nseen,196608);
        EQ(pc_snd_seq_event_count(0,1),3);EQ(pc_snd_seq_event_count(1,0),3);
        ticks(1);EQ(nseen,262144);EQ(pc_snd_seq_event_count(0,0),262134);
        EQ(pc_snd_seq_event_count(0,1),5);EQ(pc_snd_seq_event_count(1,0),5);
        EQ(SsIsEos(0,0),1);EQ(SsIsEos(0,1),0);EQ(SsIsEos(1,0),0);
    }
}
void pc_sndtest_sequences(void) {
    timing_and_voices();pitches_ranges_controls();controls_repeats_sep();bounds_and_allocator();
    table_limits_and_reset();invalid_ids_and_modes();api_records();
    global_event_cap();event_cap_fairness();
}
