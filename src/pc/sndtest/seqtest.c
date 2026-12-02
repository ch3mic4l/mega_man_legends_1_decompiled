/* Synthetic public-format SEQ/SEP and VH vectors, never extracted game bytes. Timing expectations integrate the
 * score's rational seconds independently, then round to the first nominal sound tick. Register vectors inspect the
 * HLE and the SPU's keyed state. S2 will measure the explicitly assumed controls/repeats/gain/tuning choices. */
#include "psyq/libsnd.h"
#include "psyq/libspu.h"
#include "../psyq/libsnd_seq.h"
#include "runtime.h"
#include "snd.h"
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#ifndef _WIN32
#include <sys/wait.h>
#else
#include "../win/child_test_win.h"
#endif
#include <unistd.h>

void pc_sndtest_eq(int64_t got, int64_t want, const char *what, int line);
#define EQ(g,w) pc_sndtest_eq((int64_t)(g),(int64_t)(w),#g,__LINE__)
#define AT 0x150000u
#define BANK 0x100000u
/* The table pitch (rule P, docs/sound-d9-alloc.md): `semis` semitones from the tone's centre plus `sixteenths` 1/16 semitone of fine
 * tune, floor(4096*2^(i/192)) shifted by the octave. */
static long table(int semis, int sixteenths) {
    int calc=semis+60, oct=calc>=0?calc/12:-((11-calc)/12), i=16*(calc-12*oct)+sixteenths, sh=oct-5;
    long step=(long)(4096*pow(2,i/192.0));
    return sh>=0?step<<sh:step>>-sh;
}
static long semis(int k) {return table(k,0);}
/* the sequencer's register for a 15-bit level (S19: the square law) */
static int sq(int64_t level) {return (u16)(level*level/16383);}   /* wide, as libsnd_seq.c's parameters() */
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
static u8 centre0=60, fine0; /* program 0 tone 0's centre and fine (the pitch vectors poke them) */
/* program 0 tone 0's volume/pan, bend ranges (+12 down, +13 up), program 0's volume/pan, the bank's (the R2 vectors poke them) */
static u8 tvol0=127, tpan0=64, bdown0=2, bup0=12, pvol0=127, ppan0=64, bvol0=127, bpan0=64;
static u8 tmode0; /* program 0 tone 0's mode byte (4 = reverb; the S20 EON vector pokes it) */
static void bank_with(u16 adsr1, u16 adsr2, u8 priority0, u8 priority5) {
    u8 *h=ps1ram+BANK,*p,*t;
    /* Two packed blocks: MIDI programs 0 and 5. Three samples, 64 bytes each. */
    memset(h,0,0xE20);
    /* PS1-layout: VH size +12, program/VAG counts +18/+22, gains +24/+25, programs +0x20,
     * packed tones +0x820/+0xA20, VAG sizes +0xC20; program count/volume/pan +0/+1/+4;
     * tone priority +0, gain/pan/centre/fine/keys +2..+7, bends +12/+13, ADSR +16/+18, VAG +22.
     * The +0x20..+0xC20 range is overwritten after open to test retained metadata. */
    memcpy(h,"pBAV",4);little(h+12,0xE20+192,4);little(h+18,2,2);little(h+22,3,2);h[24]=bvol0;h[25]=bpan0;
    p=h+0x20;p[0]=1;p[1]=pvol0;p[4]=ppan0;
    p+=5*16;p[0]=2;p[1]=127;p[4]=64;
    t=h+0x820;t[0]=priority0;t[1]=tmode0;t[2]=tvol0;t[3]=tpan0;t[4]=centre0;t[5]=fine0;t[6]=0;t[7]=127;t[12]=bdown0;t[13]=bup0;little(t+16,adsr1,2);little(t+18,adsr2,2);
    little(t+22,1,2);
    t=h+0xA20;memcpy(t,h+0x820,32);t[0]=priority5;t[6]=48;t[7]=60;little(t+16,0x1234,2);little(t+18,0x4321,2);little(t+22,2,2);
    t+=32;memcpy(t,h+0xA20,32);t[4]=72;t[5]=64;t[6]=61;t[7]=72;little(t+22,3,2);
    little(h+0xC20+2,8,2);little(h+0xC20+4,8,2);little(h+0xC20+6,8,2);
    EQ(SsVabOpenHeadSticky(h,0,0x2000),0);
    /* Changes after open must not change the copied program/tone data. */
    memset(h+0x20,0xA5,0xC00);
    SsSetReservedVoice(3);
}
/* program 0's tone with ADSR 0 and no tone priorities: the vectors the tests before S11 were written for */
static void bank(void) {bank_with(0,0,0,0);}
static struct Seen {int a,s;u32 tick;u8 status,key,value;} seen[256];
static int nseen;
static void observe(int a,int s,u32 tick,u8 status,u8 key,u8 value) {
    if(nseen<256)seen[nseen]=(struct Seen){a,s,tick,status,key,value};
    nseen++;
}
static void setup(void) {pc_snd_reset();pc_spu_reset();SsSetTableSize(NULL,4,4);nseen=0;pc_snd_seq_observe(observe);}
static void ticks(int n) {while(n--)pc_snd_seq_tick();}
static u32 koff;  /* the key-off masks pc_spu_key_off writes (rule K) */
static void on_key(int on, u32 mask) {if(!on)koff|=mask;}

/* D9 S20 (R1, the route): the sequencer tick's key write stores EON after its key on (SpuSetKey(1, ..) then SpuSetReverbVoice),
 * the keyed voice's bit from its tone's mode byte, the other bits as they were (0x6B82 -> 0x6B83, as the jingle's first key on
 * set its voices' bits over the stage music's). */
static u32 eon_log[8][2];
static int eon_n;
static void eon_reg(u32 reg,u16 v) {
    if(reg!=PC_SPU_REG_EON_LO&&reg!=PC_SPU_REG_EON_HI)return;
    if(eon_n<8){eon_log[eon_n][0]=reg;eon_log[eon_n][1]=v;}
    eon_n++;
}
static void eon_key(int on,u32 mask) {
    if(!on)return;
    if(eon_n<8){eon_log[eon_n][0]=0;eon_log[eon_n][1]=mask;}
    eon_n++;
}
static void reverb_eon_order(void) {
    setup();tmode0=4;bank();tmode0=0;
    seq(AT,short_events,sizeof(short_events),60,1000000);EQ(SsSeqOpen(AT,0),0);
    pc_spu_reverb_reg_write(PC_SPU_REG_EON_LO,0x6B82);
    pc_spu_observe_reverb_regs(eon_reg);pc_spu_observe_keys(eon_key);eon_n=0;
    SsSeqPlay(0,1,1);ticks(3);       /* the note is dispatched at the first tick, keyed at the second */
    EQ(eon_n,3);
    EQ(eon_log[0][0],0);EQ(eon_log[0][1],1);                        /* the key on, voice 0 */
    EQ(eon_log[1][0],PC_SPU_REG_EON_LO);EQ(eon_log[1][1],0x6B83);
    EQ(eon_log[2][0],PC_SPU_REG_EON_HI);EQ(eon_log[2][1],0);
    pc_spu_observe_reverb_regs(NULL);pc_spu_observe_keys(NULL);
    SsSeqClose(0);
}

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
    EQ(pc_spu_voice_state(0).phase,PC_SPU_PHASE_OFF);   /* a tick's keys reach the SPU at the next tick's start (D9 S18) */
    ticks(1);EQ(nseen,4);EQ(pc_snd_seq_voice(1,&p),1);EQ(p.start,0x2080);
    EQ(p.pitch,table(0,8));EQ(pc_snd_seq_voice(2,&p),0); /* outside range */
    EQ(pc_spu_voice_state(0).phase,PC_SPU_PHASE_ATTACK);EQ(pc_spu_voice_state(0).current,0x2040);
    ticks(1);EQ(pc_snd_seq_voice(0,&p),0);EQ(pc_spu_voice_state(0).phase,PC_SPU_PHASE_ATTACK);
    EQ(pc_snd_seq_voice(1,&p),1);EQ(p.vol_l,sq(129*64));EQ(p.vol_r,sq(129*64/63));   /* CC10 0 on a held note: as 1 (S19) */
    ticks(1);EQ(pc_snd_seq_voice(1,&p),1);EQ(p.pitch,2*table(0,8));EQ(pc_spu_voice_state(0).phase,PC_SPU_PHASE_RELEASE);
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
    EQ(pc_snd_seq_voice(2,&p),1);EQ(p.pitch,table(-11,8));
    ticks(1);EQ(pc_snd_seq_voice(0,&p),1);EQ(p.vol_l,0);EQ(p.vol_r,0);
    ticks(1);EQ(pc_snd_seq_voice(1,&p),1);EQ(p.pitch,llround(4096*pow(2,-2.0/12)));
    ticks(1);for(i=0;i<4;i++)EQ(pc_snd_seq_voice(i,&p),0);
    ticks(1);EQ(SsIsEos(0,0),0);
    /* Live pan and sequence stereo gains, no other attenuation. */
    setup();bank();seq(AT,short_events,sizeof(short_events),60,1000000);EQ(SsSeqOpen(AT,0),0);SsSeqPlay(0,1,1);ticks(1);
    func_80070694(0,0,0,64);EQ(pc_snd_seq_voice(0,&p),1);EQ(p.vol_l,0);EQ(p.vol_r,sq(16383*64/127));
    /* No reservation drops notes. With one reserved voice the tick's second note takes the voice keyed in that same tick (rule A,
     * the last resort: fixture A4a), and a later note steals it in its turn. */
    {
        static const u8 full[]={0,0x90,60,127,0,61,127,2,60,0,0,62,127,2,0xFF,0x2F,0};
        setup();bank();SsSetReservedVoice(0);seq(AT,full,sizeof(full),60,1000000);
        EQ(SsSeqOpen(AT,0),0);SsSeqPlay(0,1,1);ticks(1);EQ(pc_snd_seq_voice(0,&p),0);
        SsSetReservedVoice(1);SsSeqPlay(0,1,1);ticks(1);EQ(pc_snd_seq_voice(0,&p),1);EQ(p.pitch,semis(1));
        EQ(pc_snd_seq_voice(1,&p),0);ticks(1);EQ(pc_snd_seq_voice(0,&p),1);
        EQ(p.pitch,semis(2));
    }
    /* Fixture A4a (limit 15, 16 notes in one tick; Redux: on 7FFF, off 1 at the 16th note's release, off 7FFF at the end): voices
     * 1..14 keep their notes, voice 0 has the 16th note's, that note's release keys voice 0 off, and the release of the note it
     * replaced finds no voice. */
    {
        static const u8 a4a[]={0,0x90,60,127,0,61,127,0,62,127,0,63,127,0,64,127,0,65,127,0,66,127,0,67,127,
            0,68,127,0,69,127,0,70,127,0,71,127,0,72,127,0,73,127,0,74,127,0,0x92,75,127,
            2,75,0,2,0x90,60,0,2,0xFF,0x2F,0};
        setup();bank();SsSetReservedVoice(15);pc_spu_observe_keys(on_key);seq(AT,a4a,sizeof(a4a),60,1000000);
        EQ(SsSeqOpen(AT,0),0);SsSeqPlay(0,1,1);koff=0;ticks(1);
        EQ(pc_snd_seq_voice(0,&p),1);EQ(p.pitch,semis(15));
        for(i=1;i<15;i++){EQ(pc_snd_seq_voice(i,&p),1);EQ(p.pitch,semis(i));}
        EQ(pc_snd_seq_voice(15,&p),0);EQ(koff,0);
        ticks(1);EQ(koff,0);EQ(pc_snd_seq_voice(0,&p),0);EQ(pc_snd_seq_voice(1,&p),1);
        ticks(1);EQ(koff,1);    /* the release dispatched in tick 2 is written at the start of tick 3 (D9 S18) */
        koff=0;ticks(1);EQ(koff,0);EQ(pc_snd_seq_voice(1,&p),1);
        ticks(3);EQ(koff,0x7FFF);EQ(SsIsEos(0,0),0);
        pc_spu_observe_keys(NULL);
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
    int i, negative_access_exited_cleanly;
#ifndef _WIN32
    int status;
    pid_t child, waited;
#endif
    setup();sep(AT,short_events,sizeof(short_events),2);EQ(SsSepOpen(AT,0,2),0);
    /* Probe the full signed access range in a child: a missing lower bound may fault, and that
     * must become a named failed check instead of taking down the rest of the synthetic suite. */
#ifdef _WIN32
    {
        uint32_t code;
        int timed_out;
        int ok = pc_test_child_run("--test-child negative-access", 20000, &code, NULL, 0, &timed_out);
        EQ(ok, 1);
        negative_access_exited_cleanly = ok && !timed_out && code == 0;
    }
#else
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
#endif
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
/* D9 S11: the voice allocator (libsnd_seq.c, pick()). The envelope only moves when the SPU renders, so a voice keyed off between two
 * renders is at level 0 and free; the release-tail cases render between the ticks. */
static void render(unsigned frames) {
    int16_t buf[2*64];
    while (frames) {
        unsigned n = frames < 64 ? frames : 64;
        pc_spu_render(buf, n);
        frames -= n;
    }
}
static void allocation(void) {
    PcSpuVoice p;
    PcSpuVoiceState st;
    u8 ev[128];
    int i, n;

    /* (Each score starts at delta 1: the first tick dispatches time 0 and time 1 alike.)
     * Lowest free and the reservation boundary: 15 notes at once take voices 0..14 in order, none of 15..23; their keys reach the
     * SPU at the next tick's start (D9 S18). Next tick an off then an on reuse the voice the off released (rule 2: nothing is rendered,
     * so every envelope is 0 and the tie goes to the lowest); the tick after, a 16th note steals the oldest held voice (rule 2:
     * equal envelopes, then the earlier key on), voice 1, not voice 0 that was keyed later. */
    n=0;
    for(i=0;i<15;i++){ev[n++]=i?0:1;ev[n++]=0x90;ev[n++]=60+i;ev[n++]=127;}
    ev[n++]=1;ev[n++]=0x90;ev[n++]=60;ev[n++]=0;ev[n++]=0;ev[n++]=0x90;ev[n++]=75;ev[n++]=127;
    ev[n++]=1;ev[n++]=0x90;ev[n++]=76;ev[n++]=127;ev[n++]=8;ev[n++]=0xFF;ev[n++]=0x2F;ev[n++]=0;
    setup();bank();SsSetReservedVoice(15);seq(AT,ev,n,60,1000000);EQ(SsSeqOpen(AT,0),0);SsSeqPlay(0,1,1);
    ticks(1);
    for(i=0;i<15;i++){EQ(pc_snd_seq_voice(i,&p),1);EQ(p.pitch,semis(i));EQ(pc_spu_voice_state(i).phase,PC_SPU_PHASE_OFF);}
    for(i=15;i<PC_SPU_VOICES;i++){EQ(pc_snd_seq_voice(i,&p),0);EQ(pc_spu_voice_state(i).phase,PC_SPU_PHASE_OFF);}
    ticks(1);EQ(pc_snd_seq_voice(0,&p),1);EQ(p.pitch,semis(15));
    for(i=0;i<15;i++)EQ(pc_spu_voice_state(i).phase,PC_SPU_PHASE_ATTACK);
    for(i=15;i<PC_SPU_VOICES;i++)EQ(pc_spu_voice_state(i).phase,PC_SPU_PHASE_OFF);
    ticks(1);EQ(pc_snd_seq_voice(1,&p),1);EQ(p.pitch,semis(16));
    EQ(pc_snd_seq_voice(0,&p),1);EQ(p.pitch,semis(15));EQ(pc_snd_seq_voice(2,&p),1);EQ(p.pitch,semis(2));
    for(i=15;i<PC_SPU_VOICES;i++)EQ(pc_spu_voice_state(i).phase,PC_SPU_PHASE_OFF);

    /* Release tail kept: ADSR 00FFh/1FCCh (fast linear attack, decay shift Fh holds the peak through the first decay tick,
     * sustain rate 7Fh holds it, linear release shift 0Ch: -8 every 2 samples, about 8,200 samples to zero). Two voices; each tick's keys reach the SPU at the next
     * tick's start (D9 S18). Voice 0's tail is still sounding, so the next note takes voice 1 (rule 1); with both releasing, the
     * lower envelope, voice 0, is reused (rule 2); once its tail has ended the voice is free again (the last note comes 2 ticks
     * after the release before it, so that release is written and rendered first). */
    {
        static const u8 tail[]={1,0x90,60,127, 1,0x90,60,0, 1,0x90,62,127, 1,0x90,62,0, 1,0x90,64,127, 1,0x90,64,0,
            2,0x90,65,127, 8,0xFF,0x2F,0};
        setup();bank_with(0x00FF,0x1FCC,0,0);SsSetReservedVoice(2);seq(AT,tail,sizeof(tail),60,1000000);
        EQ(SsSeqOpen(AT,0),0);SsSeqPlay(0,1,1);
        ticks(1);EQ(pc_snd_seq_voice(0,&p),1);EQ(p.pitch,4096);EQ(pc_spu_voice_state(0).phase,PC_SPU_PHASE_OFF);
        ticks(1);EQ(pc_snd_seq_voice(0,&p),0);render(256);
        st=pc_spu_voice_state(0);EQ(st.phase,PC_SPU_PHASE_SUSTAIN);EQ(st.envx,0x7FFF);
        ticks(1);EQ(pc_snd_seq_voice(0,&p),0);EQ(pc_snd_seq_voice(1,&p),1);EQ(p.pitch,semis(2));render(256);
        st=pc_spu_voice_state(0);EQ(st.phase,PC_SPU_PHASE_RELEASE);EQ(st.envx>0x7000,1);
        ticks(1);render(256);
        EQ(pc_spu_voice_state(0).envx<pc_spu_voice_state(1).envx,1);EQ(pc_spu_voice_state(0).envx>0,1);
        ticks(1);EQ(pc_snd_seq_voice(0,&p),1);EQ(p.pitch,semis(4));EQ(pc_snd_seq_voice(1,&p),0);
        render(256);
        ticks(1);render(256);
        ticks(1);render(9000);
        for(i=0;i<2;i++){st=pc_spu_voice_state(i);EQ(st.envx,0);}
        ticks(1);EQ(pc_snd_seq_voice(0,&p),1);EQ(p.pitch,semis(5));EQ(pc_snd_seq_voice(1,&p),0);
    }

    /* Rule A (fixtures A1-A3): ADSR 28FFh/1FCCh (linear attack shift 0Ah, +14 a sample, about 2,340 samples to 7FFFh;
     * decay shift Fh and sustain rate 7Fh hold the peak; linear release, -8 every 2 samples); three voices. Voice 0 sustains at 7FFFh and voice 1
     * is still in its attack when two notes key in one tick: the first takes free voice 2, the second steals voice 1, the lowest
     * envelope, over the older sustained voice 0, passing over voice 2 keyed in that same tick. Next tick voice 0 is released at
     * 7FFFh and a note steals voice 2: voices 1 and 2 tie on envelope and key-on tick, the one keyed first goes (voice 2, keyed
     * before voice 1 in their tick; the key-on order, S19 R2 r2_over), and the releasing voice at a high level is passed over. The score leaves a tick between its key groups: each tick's keys reach the
     * SPU at the next tick's start (D9 S18), where they are rendered before the next group's choice. */
    {
        static const u8 env[]={1,0x90,60,127, 2,0x90,62,127, 2,0x90,64,127, 0,0x90,65,127, 2,0x90,60,0, 0,0x90,67,127,
            8,0xFF,0x2F,0};
        setup();bank_with(0x28FF,0x1FCC,0,0);SsSetReservedVoice(3);seq(AT,env,sizeof(env),60,1000000);
        EQ(SsSeqOpen(AT,0),0);SsSeqPlay(0,1,1);
        ticks(2);render(4000);st=pc_spu_voice_state(0);EQ(st.phase,PC_SPU_PHASE_SUSTAIN);EQ(st.envx,0x7FFF);
        ticks(2);render(500);st=pc_spu_voice_state(1);EQ(st.phase,PC_SPU_PHASE_ATTACK);EQ(st.envx>0&&st.envx<0x7FFF,1);
        ticks(1);EQ(pc_snd_seq_voice(0,&p),1);EQ(p.pitch,4096);EQ(pc_snd_seq_voice(1,&p),1);EQ(p.pitch,semis(5));
        EQ(pc_snd_seq_voice(2,&p),1);EQ(p.pitch,semis(4));
        ticks(1);render(256);EQ(pc_spu_voice_state(1).envx,pc_spu_voice_state(2).envx);EQ(pc_spu_voice_state(1).envx<0x7FFF,1);
        ticks(1);EQ(pc_snd_seq_voice(0,&p),0);
        EQ(pc_snd_seq_voice(1,&p),1);EQ(p.pitch,semis(5));EQ(pc_snd_seq_voice(2,&p),1);EQ(p.pitch,semis(7));
        ticks(1);st=pc_spu_voice_state(0);EQ(st.phase,PC_SPU_PHASE_RELEASE);EQ(st.envx,0x7FFF);
    }

    /* Priority order (rule 2, [?]): program 0's tone priority 5, program 5's 3; two voices. A priority-5 note steals the priority-3
     * voice 1 though voice 0 is as old; a priority-3 note finds no voice at or below its priority and is dropped; a priority-5
     * note then steals the older of two equal voices, voice 0. */
    {
        static const u8 prio[]={1,0xC1,5, 0,0x90,60,127, 0,0x91,50,127, 1,0x90,62,127, 1,0x91,52,127, 1,0x90,64,127,
            8,0xFF,0x2F,0};
        setup();bank_with(0,0,5,3);SsSetReservedVoice(2);seq(AT,prio,sizeof(prio),60,1000000);
        EQ(SsSeqOpen(AT,0),0);SsSeqPlay(0,1,1);
        ticks(1);EQ(pc_snd_seq_voice(0,&p),1);EQ(p.pitch,4096);EQ(pc_snd_seq_voice(1,&p),1);EQ(p.pitch,semis(-10));
        ticks(1);EQ(pc_snd_seq_voice(0,&p),1);EQ(p.pitch,4096);EQ(pc_snd_seq_voice(1,&p),1);EQ(p.pitch,semis(2));
        ticks(1);EQ(pc_snd_seq_voice(0,&p),1);EQ(p.pitch,4096);EQ(pc_snd_seq_voice(1,&p),1);EQ(p.pitch,semis(2));
        ticks(1);EQ(pc_snd_seq_voice(0,&p),1);EQ(p.pitch,semis(4));EQ(pc_snd_seq_voice(1,&p),1);EQ(p.pitch,semis(2));
    }

    /* SsUtKeyOnV / SsUtKeyOffV: queued to the tick, the shadow (the key written) with them (S19, R2 r2_ks). An off then an on in one
     * tick leave the voice keyed; an on then an off leave it unkeyed (R2 r2_pair). A voice SsUtKeyOnV keyed is passed over by the
     * sequencer while a free voice is left (R2 r2_hold), and a voice outside the reservation may be keyed. */
    {
        setup();bank();SsSetReservedVoice(3);
        EQ(SsUtKeyOnV(0,0,0,0,60,0,127,127),0);EQ(pc_snd_spu_pending(),1);EQ(pc_snd_spu_key_shadow()&1,0);
        EQ(pc_spu_voice_state(0).phase,PC_SPU_PHASE_OFF);EQ(pc_spu_voice_regs(0,&p),0);EQ(p.pitch,0);   /* registers at the tick too */
        ticks(1);EQ(pc_snd_spu_pending(),0);EQ(pc_spu_voice_state(0).phase,PC_SPU_PHASE_ATTACK);EQ(pc_snd_spu_key_shadow()&1,1);
        EQ(pc_spu_voice_regs(0,&p),0);EQ(p.pitch,4096);
        SsUtKeyOffV(0);EQ(pc_snd_spu_pending(),1);EQ(pc_snd_spu_key_shadow()&1,1);
        EQ(SsUtKeyOnV(0,0,0,0,62,0,127,127),0);EQ(pc_snd_spu_pending(),1);EQ(pc_snd_spu_key_shadow()&1,1);
        render(64);EQ(pc_spu_voice_state(0).envx>0,1);
        ticks(1);EQ(pc_snd_spu_pending(),0);st=pc_spu_voice_state(0);EQ(st.phase,PC_SPU_PHASE_ATTACK);EQ(st.envx,0);
        EQ(SsUtKeyOnV(20,0,0,0,60,0,127,127),20);EQ(pc_snd_spu_pending(),1u<<20);SsUtKeyOffV(20);
        ticks(1);EQ(pc_snd_spu_pending(),0);EQ(pc_spu_voice_state(20).phase,PC_SPU_PHASE_OFF);
        seq(AT,short_events,sizeof(short_events),60,1000000);EQ(SsSeqOpen(AT,0),0);SsSeqPlay(0,1,1);
        ticks(1);EQ(pc_snd_seq_voice(0,&p),0);EQ(pc_snd_seq_voice(1,&p),1);EQ(p.pitch,4096);
        SsUtKeyOffV(0);ticks(2);SsSeqPlay(0,1,1);ticks(1);EQ(pc_snd_seq_voice(0,&p),1);EQ(p.pitch,4096);
        EQ(SsUtKeyOnV(PC_SPU_VOICES,0,0,0,60,0,127,127),-1);EQ(SsUtKeyOnV(1,0,1,0,60,0,127,127),-1);
    }
    /* Rule P vectors (docs/sound-d9-alloc.md). [M] Redux fixtures: the tone's fine raises the pitch in 1/16 semitone (tone fine 16:
     * 0x101D), the step table floors (0x16A0, rounding would give 0x16A1), and the capture's 0x6A180 key on (centre 66, fine 57,
     * note 55: 0x8B1). [A] no fixture has them: the call's fine adds to the tone's (call fine 16: 0x101D), and a sum of a full
     * semitone carries into the note (tone 120 + call 8). The shift clamp: the extreme notes give the top pitch and 0. */
    {
        fine0=16;setup();bank();fine0=0;
        SsUtKeyOnV(0,0,0,0,60,0,127,127);ticks(1);EQ(pc_spu_voice_regs(0,&p),0);EQ(p.pitch,0x101D);
        setup();bank();
        SsUtKeyOnV(0,0,0,0,60,16,127,127);SsUtKeyOnV(1,0,0,0,66,0,127,127);ticks(1);
        EQ(pc_spu_voice_regs(0,&p),0);EQ(p.pitch,0x101D);EQ(pc_spu_voice_regs(1,&p),0);EQ(p.pitch,0x16A0);
        centre0=66;fine0=57;setup();bank();centre0=60;fine0=0;
        SsUtKeyOnV(0,0,0,0,55,0,127,127);ticks(1);EQ(pc_spu_voice_regs(0,&p),0);EQ(p.pitch,0x8B1);
        fine0=120;setup();bank();fine0=0;
        SsUtKeyOnV(0,0,0,0,60,8,127,127);ticks(1);EQ(pc_spu_voice_regs(0,&p),0);EQ(p.pitch,semis(1));
        setup();bank();
        SsUtKeyOnV(0,0,0,0,32767,0,127,127);SsUtKeyOnV(1,0,0,0,-32768,0,127,127);ticks(1);
        EQ(pc_spu_voice_regs(0,&p),0);EQ(p.pitch,PC_SPU_PITCH_MAX);EQ(pc_spu_voice_regs(1,&p),0);EQ(p.pitch,0);
    }
    /* no hold (S19, R2 r2_hold: the 15th note of a tick took the voice SsUtKeyOnV keyed): with one reserved voice that SsUtKeyOnV
     * keyed (flushed, nothing pending), the sequencer's note takes it by rule 2, and the voice is the score's from then on */
    {
        setup();bank();SsSetReservedVoice(1);
        EQ(SsUtKeyOnV(0,0,0,0,62,0,127,127),0);ticks(1);EQ(pc_snd_spu_pending(),0);
        seq(AT,short_events,sizeof(short_events),60,1000000);EQ(SsSeqOpen(AT,0),0);SsSeqPlay(0,1,1);
        ticks(1);EQ(pc_snd_seq_voice(0,&p),1);EQ(p.pitch,4096);
    }
    /* SsUtKeyOffV on a sequence's voice ends its ownership (r1 review P1): one reserved voice holds a priority-5 note; SsUtKeyOffV
     * keys it off and its release ends (ADSR 0: the voice is off); a priority-3 note then takes the voice (rule 1) though the score's own key off is still to
     * come, and that key off later leaves the new note alone. */
    {
        static const u8 own[]={1,0xC1,5, 0,0x90,60,127, 2,0x91,50,127, 1,0x90,60,0, 8,0xFF,0x2F,0};
        setup();bank_with(0,0,5,3);SsSetReservedVoice(1);seq(AT,own,sizeof(own),60,1000000);
        EQ(SsSeqOpen(AT,0),0);SsSeqPlay(0,1,1);
        ticks(1);EQ(pc_snd_seq_voice(0,&p),1);EQ(p.pitch,4096);
        SsUtKeyOffV(0);EQ(pc_snd_seq_voice(0,&p),0);EQ(pc_snd_spu_pending(),1);
        ticks(1);EQ(pc_snd_spu_pending(),0);render(256);
        st=pc_spu_voice_state(0);EQ(st.phase,PC_SPU_PHASE_OFF);EQ(st.envx,0);
        ticks(1);EQ(pc_snd_seq_voice(0,&p),1);EQ(p.pitch,semis(-10));EQ(pc_spu_voice_state(0).phase,PC_SPU_PHASE_OFF);
        ticks(1);EQ(pc_snd_seq_voice(0,&p),1);EQ(p.pitch,semis(-10));EQ(pc_spu_voice_state(0).phase,PC_SPU_PHASE_ATTACK);
    }
    /* Rule K (docs/sound-d9-alloc.md): a stop keys off every voice the score has keyed since SsSeqOpen, sounding or not. SsSeqClose,
     * a game call, queues the off of voice 0 to the next tick (voice 20, which SsUtKeyOnV holds, keeps sounding); the end of a
     * score, found inside a tick, keys voice 0 off at the next tick's start with that tick's note offs (D9 S18) and leaves voice 1,
     * which SsUtKeyOnV holds, sounding. A third score keys voices 0 and 1 and releases both; its end, a tick later, keys off 0x3
     * again, and its close once more (the mask is kept). */
    {
        static const u8 hold[]={1,0x90,60,127, 8,0xFF,0x2F,0};
        static const u8 end[]={1,0x90,60,127, 1,0xFF,0x2F,0};
        static const u8 two[]={1,0x90,60,127, 0,62,127, 1,60,0, 0,62,0, 1,0xFF,0x2F,0};
        setup();bank();SsSetReservedVoice(3);pc_spu_observe_keys(on_key);
        EQ(SsUtKeyOnV(20,0,0,0,60,0,127,127),20);seq(AT,hold,sizeof(hold),60,1000000);EQ(SsSeqOpen(AT,0),0);SsSeqPlay(0,1,1);
        ticks(2);EQ(pc_snd_seq_voice(0,&p),1);koff=0;      /* tick 2 writes tick 1's key on */
        SsSeqClose(0);EQ(pc_snd_spu_pending(),1);EQ(koff,0);EQ(pc_spu_voice_state(0).phase,PC_SPU_PHASE_ATTACK);
        ticks(1);EQ(koff,1);EQ(pc_snd_spu_pending(),0);EQ(pc_spu_voice_state(0).phase,PC_SPU_PHASE_RELEASE);
        EQ(pc_spu_voice_state(20).phase,PC_SPU_PHASE_ATTACK);
        setup();bank();SsSetReservedVoice(3);
        EQ(SsUtKeyOnV(1,0,0,0,60,0,127,127),1);seq(AT,end,sizeof(end),60,1000000);EQ(SsSeqOpen(AT,0),0);SsSeqPlay(0,1,1);
        ticks(1);EQ(pc_snd_seq_voice(0,&p),1);EQ(pc_spu_voice_state(1).phase,PC_SPU_PHASE_ATTACK);koff=0;
        ticks(1);EQ(koff,0);EQ(pc_snd_seq_voice(0,&p),0);EQ(pc_spu_voice_state(0).phase,PC_SPU_PHASE_ATTACK);
        ticks(1);EQ(koff,1);EQ(pc_snd_spu_pending(),0);
        EQ(pc_spu_voice_state(0).phase,PC_SPU_PHASE_RELEASE);EQ(pc_spu_voice_state(1).phase,PC_SPU_PHASE_ATTACK);
        setup();bank();SsSetReservedVoice(3);pc_spu_observe_keys(on_key);
        seq(AT,two,sizeof(two),60,1000000);EQ(SsSeqOpen(AT,0),0);SsSeqPlay(0,1,1);
        ticks(1);koff=0;ticks(1);EQ(koff,0);ticks(1);EQ(koff,3);koff=0;ticks(1);EQ(koff,3);EQ(pc_snd_seq_voice(0,&p),0);
        koff=0;SsSeqClose(0);ticks(1);EQ(koff,3);
        pc_spu_observe_keys(NULL);
    }
}
/* D9 S19: one case per R2 fixture (docs/sound-d9-study.md, "R2 fixture observations"), the recorded registers as the expected
 * values. The fixtures ran on the menu's VAB with its header fields set (neutral: tone/program/bank volume 127, pans 64); here
 * bank_with's program 0 tone 0 gets the same fields. */
static void r2_reset(void) {tvol0=127;tpan0=64;bdown0=2;bup0=12;pvol0=127;ppan0=64;bvol0=127;bpan0=64;centre0=60;fine0=0;}
/* one note (key 60) with CC7, CC10, CC11 sent first (a negative value: not sent), its voice-0 registers after the tick */
static PcSpuVoice r2_note(int vel, int c7, int c10, int c11) {
    u8 e[32];
    int n=0;
    PcSpuVoice p;
    memset(&p,0,sizeof p);
    if(c7>=0){e[n++]=0;e[n++]=0xB0;e[n++]=7;e[n++]=(u8)c7;}
    if(c10>=0){e[n++]=0;e[n++]=0xB0;e[n++]=10;e[n++]=(u8)c10;}
    if(c11>=0){e[n++]=0;e[n++]=0xB0;e[n++]=11;e[n++]=(u8)c11;}
    e[n++]=0;e[n++]=0x90;e[n++]=60;e[n++]=(u8)vel;e[n++]=4;e[n++]=0xFF;e[n++]=0x2F;e[n++]=0;
    setup();bank();seq(AT,e,(u32)n,60,1000000);EQ(SsSeqOpen(AT,0),0);SsSeqPlay(0,1,1);ticks(1);
    EQ(pc_snd_seq_voice(0,&p),1);
    return p;
}
#define R2_VOL(vel,c7,c10,c11,l,r) do{PcSpuVoice q_=r2_note(vel,c7,c10,c11);EQ(q_.vol_l,l);EQ(q_.vol_r,r);}while(0)
/* m7-sndfix2 r2 (synthetic, not an R2 fixture): bank, tone and program volume bytes 255, which the bank accepts; pans 64, velocity,
 * CC7, CC11 and the sequence volume 127. The level goes 16383, 32895, 66049, 132618; its square 17587533924 is past INT_MAX, and the
 * register is the low 16 bits of 17587533924 / 16383 = 1073523: 0x6173 (the libsnd_seq.c comment: no claim about the original).
 * SsUtKeyOnV's linear gain is 132618.1, +0.5 truncated: 132618, low 16 bits 0x060A. The old int square gave 24883 here on x86-64
 * (this case failed on it); the old double-to-u16 conversion gave 0x060A too, so only a float-cast-overflow sanitizer sees it. */
static void wide_volume_bytes(void) {
    PcSpuVoice p;
    tvol0=pvol0=bvol0=255;
    R2_VOL(127,127,64,127,0x6173,0x6173);
    func_80070634(0,127,127);EQ(pc_snd_seq_voice(0,&p),1);EQ(p.vol_l,0x6173);EQ(p.vol_r,0x6173);   /* the update path */
    setup();bank();SsSetReservedVoice(15);
    EQ(SsUtKeyOnV(0,0,0,0,60,0,127,127),0);ticks(1);EQ(pc_spu_voice_regs(0,&p),0);EQ(p.vol_l,0x060A);EQ(p.vol_r,0x060A);
    r2_reset();
}
static void r2_fixtures(void) {
    PcSpuVoice p;
    int i, n2;
    r2_reset();
    /* r2_gain: velocity, CC7, CC11 (the square law); the first note with no controller sent: CC7 127, CC10 64, CC11 127 */
    R2_VOL(127,-1,-1,-1,0x3FFF,0x3FFF);R2_VOL(127,127,64,127,0x3FFF,0x3FFF);
    R2_VOL(100,-1,-1,-1,0x27AD,0x27AD);R2_VOL(64,-1,-1,-1,0x1040,0x1040);R2_VOL(32,-1,-1,-1,0x410,0x410);R2_VOL(1,-1,-1,-1,1,1);
    R2_VOL(127,100,-1,-1,0x27AD,0x27AD);R2_VOL(127,64,-1,-1,0x1040,0x1040);R2_VOL(127,1,-1,-1,1,1);R2_VOL(127,0,-1,-1,0,0);
    R2_VOL(127,-1,-1,100,0x27AD,0x27AD);R2_VOL(127,-1,-1,64,0x1040,0x1040);R2_VOL(127,-1,-1,0,0,0);
    R2_VOL(100,100,-1,127,0x1823,0x1823);R2_VOL(64,64,-1,64,0x108,0x108);R2_VOL(100,64,-1,100,0x625,0x625);
    /* r2_gain_t, r2_gain_p, r2_gain_b: tone, program, bank volume 100 */
    tvol0=100;R2_VOL(127,-1,-1,-1,0x27AD,0x27AD);R2_VOL(64,100,-1,-1,0x625,0x625);r2_reset();
    pvol0=100;R2_VOL(127,-1,-1,-1,0x27AD,0x27AD);R2_VOL(64,100,-1,-1,0x625,0x625);r2_reset();
    bvol0=100;R2_VOL(127,-1,-1,-1,0x27AD,0x27AD);R2_VOL(64,100,-1,-1,0x625,0x625);r2_reset();
    /* r2_pan: CC10 at centred tone/program/bank pans */
    {
        static const int pan[13]={0,1,16,32,48,63,64,65,80,96,112,126,127};
        static const u16 l[13]={0x3FFF,0x3FFF,0x3FFF,0x3FFF,0x3FFF,0x3FFF,0x3FFF,0x3DF9,0x239D,0xF7E,0x3A0,4,0};
        static const u16 r[13]={0,4,0x420,0x1082,0x2525,0x3FFF,0x3FFF,0x3FFF,0x3FFF,0x3FFF,0x3FFF,0x3FFF,0x3FFF};
        for(i=0;i<13;i++)R2_VOL(127,-1,pan[i],-1,l[i],r[i]);
    }
    /* r2_pan_t (tone pan 32), r2_pan_p (program pan 96), r2_pan_b (bank pan 32: not used); CC10 0, 32, 64, 96, 127 */
    tpan0=32;R2_VOL(127,-1,0,-1,0x3FFF,0);R2_VOL(127,-1,32,-1,0x3FFF,0x442);R2_VOL(127,-1,64,-1,0x3FFF,0x1082);
    R2_VOL(127,-1,96,-1,0xF7E,0x1082);R2_VOL(127,-1,127,-1,0,0x1082);r2_reset();
    ppan0=96;R2_VOL(127,-1,0,-1,0xF7E,0);R2_VOL(127,-1,32,-1,0xF7E,0x1082);R2_VOL(127,-1,64,-1,0xF7E,0x3FFF);
    R2_VOL(127,-1,96,-1,0x3C0,0x3FFF);R2_VOL(127,-1,127,-1,0,0x3FFF);r2_reset();
    bpan0=32;R2_VOL(127,-1,0,-1,0x3FFF,0);R2_VOL(127,-1,32,-1,0x3FFF,0x1082);R2_VOL(127,-1,64,-1,0x3FFF,0x3FFF);
    R2_VOL(127,-1,96,-1,0xF7E,0x3FFF);R2_VOL(127,-1,127,-1,0,0x3FFF);r2_reset();
    /* r2_pan's held note, then r2_mono: CC10 sent to a sounding note (0 acts as 1); SsSetMono changes no volume */
    {
        static const u8 held[]={0,0x92,62,100, 2,0xB2,10,0, 1,10,127, 4,0x92,62,0, 1,0xFF,0x2F,0};
        setup();bank();seq(AT,held,sizeof(held),60,1000000);EQ(SsSeqOpen(AT,0),0);SsSeqPlay(0,1,1);
        ticks(1);EQ(pc_snd_seq_voice(0,&p),1);EQ(p.vol_l,0x27AD);EQ(p.vol_r,0x27AD);
        ticks(1);EQ(pc_snd_seq_voice(0,&p),1);EQ(p.vol_l,0x27AD);EQ(p.vol_r,2);
        SsSetMono();
        ticks(1);EQ(pc_snd_seq_voice(0,&p),1);EQ(p.vol_l,0);EQ(p.vol_r,0x27AD);
        SsSetStereo();
        SsSetMono();R2_VOL(127,-1,0,-1,0x3FFF,0);R2_VOL(127,-1,127,-1,0,0x3FFF);R2_VOL(127,-1,32,-1,0x3FFF,0x1082);SsSetStereo();
    }
    /* r2_svol: the sequence volume under a held note (velocity 100); above 127 and -1 are 127 */
    {
        static const u8 held[]={0,0x90,60,100, 60,60,0, 1,0xFF,0x2F,0};
        static const int sv[9][4]={{127,127,0x27AD,0x27AD},{100,100,0x1899,0x1899},{64,64,0xA12,0xA12},{127,0,0x27AD,0},
            {0,127,0,0x27AD},{1,1,0,0},{200,200,0x27AD,0x27AD},{-1,64,0x27AD,0xA12},{127,127,0x27AD,0x27AD}};
        setup();bank();seq(AT,held,sizeof(held),60,1000000);EQ(SsSeqOpen(AT,0),0);SsSeqPlay(0,1,1);ticks(1);
        for(i=0;i<9;i++){func_80070634(0,(s16)sv[i][0],(s16)sv[i][1]);ticks(1);
            EQ(pc_snd_seq_voice(0,&p),1);EQ(p.vol_l,sv[i][2]);EQ(p.vol_r,sv[i][3]);}
        func_80070694(0,0,100,50);ticks(1);EQ(pc_snd_seq_voice(0,&p),1);EQ(p.vol_l,0x1899);EQ(p.vol_r,0x625);
    }
    /* r2_bend (down 12, up 2) and r2_bend_s (down 2, up 12): a held note (centre 78, fine 57: 5CDh) bent through the range; then
     * a note keyed on a bent channel starts unbent */
    {
        static const u16 bend[12]={0,1,0x80,0x1000,0x1FFF,0x2000,0x2001,0x2080,0x3000,0x3F80,0x3FFF,0x2000};
        static const u16 want[12]={0x2E6,0x2E6,0x2EE,0x41A,0x5BD,0x5CD,0x5CD,0x5CD,0x625,0x683,0x683,0x5CD};
        u8 e[80];
        int n=0;
        e[n++]=0;e[n++]=0x90;e[n++]=60;e[n++]=100;
        for(i=0;i<12;i++){e[n++]=(u8)(i?1:2);e[n++]=0xE0;e[n++]=bend[i]&0x7F;e[n++]=(u8)(bend[i]>>7);}
        e[n++]=1;e[n++]=0xE2;e[n++]=0x7F;e[n++]=0x7F;e[n++]=0;e[n++]=0x92;e[n++]=60;e[n++]=100;
        e[n++]=2;e[n++]=0xFF;e[n++]=0x2F;e[n++]=0;
        centre0=78;fine0=57;bdown0=12;bup0=2;
        setup();bank();seq(AT,e,(u32)n,60,1000000);EQ(SsSeqOpen(AT,0),0);SsSeqPlay(0,1,1);
        ticks(1);EQ(pc_snd_seq_voice(0,&p),1);EQ(p.pitch,0x5CD);
        for(i=0;i<12;i++){ticks(1);EQ(pc_snd_seq_voice(0,&p),1);EQ(p.pitch,want[i]);}
        ticks(1);EQ(pc_snd_seq_voice(1,&p),1);EQ(p.pitch,0x5CD);
        bdown0=2;bup0=12;
        {
            static const u8 s2[]={0,0x90,60,100, 2,0xE0,0,0, 1,0x7F,0x7F, 1,0,0x40, 1,0xFF,0x2F,0};
            setup();bank();seq(AT,s2,sizeof(s2),60,1000000);EQ(SsSeqOpen(AT,0),0);SsSeqPlay(0,1,1);
            ticks(2);EQ(pc_snd_seq_voice(0,&p),1);EQ(p.pitch,0x52B);
            ticks(1);EQ(pc_snd_seq_voice(0,&p),1);EQ(p.pitch,0xB9A);
            ticks(1);EQ(pc_snd_seq_voice(0,&p),1);EQ(p.pitch,0x5CD);
        }
        r2_reset();
    }
    /* r2_hold: SsUtKeyOnV's voice is passed over while a voice is free, then taken by the 15th note of the tick; its gain is
     * linear (tone 16, bank 100: 1625) */
    {
        u8 e[80];
        int n=0;
        tvol0=16;bvol0=100;setup();bank();r2_reset();SsSetReservedVoice(15);
        EQ(SsUtKeyOnV(0,0,0,0,60,0,127,127),0);ticks(1);EQ(pc_spu_voice_regs(0,&p),0);EQ(p.vol_l,1625);EQ(p.vol_r,1625);
        for(i=0;i<15;i++){e[n++]=0;e[n++]=0x90;e[n++]=(u8)(61+i);e[n++]=127;}
        e[n++]=4;e[n++]=0xFF;e[n++]=0x2F;e[n++]=0;
        seq(AT,e,(u32)n,60,1000000);EQ(SsSeqOpen(AT,0),0);SsSeqPlay(0,1,1);ticks(1);
        for(i=1;i<15;i++){EQ(pc_snd_seq_voice(i,&p),1);EQ(p.pitch,semis(i));}
        EQ(pc_snd_seq_voice(0,&p),1);EQ(p.pitch,semis(15));
    }
    /* r2_pair: SpuSetKey leaves libsnd's queue alone (SsUtKeyOnV, SpuSetKey(0) in one frame: the off now, the on still at the
     * tick); two SsUtKeyOnV of one voice in one frame: one key on with the second's registers */
    {
        setup();bank();
        EQ(SsUtKeyOnV(0,0,0,0,60,0,127,127),0);SpuSetKey(0,1);EQ(pc_snd_spu_pending(),1);
        ticks(1);EQ(pc_spu_voice_state(0).phase,PC_SPU_PHASE_ATTACK);EQ(pc_snd_spu_key_shadow(),1);
        EQ(SsUtKeyOnV(1,0,0,0,60,0,127,127),1);EQ(SsUtKeyOnV(1,0,0,0,62,0,64,64),1);
        ticks(1);EQ(pc_spu_voice_regs(1,&p),0);EQ(p.pitch,semis(2));EQ(p.vol_l,8256);EQ(p.vol_r,8256);
        EQ(pc_spu_voice_state(1).phase,PC_SPU_PHASE_ATTACK);
    }
    /* r2_over / r2_over2: 17 notes on 15 voices, in one tick or 15 + 2: the 16th takes voice 0, the 17th voice 1 */
    for(n2=0;n2<2;n2++){
        u8 e[96];
        int n=0;
        for(i=0;i<17;i++){e[n++]=(u8)(n2&&i==15);e[n++]=0x90;e[n++]=(u8)(60+i);e[n++]=127;}
        e[n++]=4;e[n++]=0xFF;e[n++]=0x2F;e[n++]=0;
        setup();bank();SsSetReservedVoice(15);seq(AT,e,(u32)n,60,1000000);EQ(SsSeqOpen(AT,0),0);SsSeqPlay(0,1,1);ticks(1+n2);
        EQ(pc_snd_seq_voice(0,&p),1);EQ(p.pitch,semis(15));EQ(pc_snd_seq_voice(1,&p),1);EQ(p.pitch,semis(16));
        EQ(pc_snd_seq_voice(2,&p),1);EQ(p.pitch,semis(2));
    }
    /* r2_prio_a / r2_prio_c: program 0 (tone priority 10, then 0) on voices 0..7, program 5 (0, then 10) on 8..14; a program-0
     * note takes the oldest voice of the lowest priority not above its own: voice 8, then voice 0 */
    for(i=0;i<2;i++){
        u8 e[96];
        int n=0,k;
        e[n++]=0;e[n++]=0xC1;e[n++]=5;
        for(k=0;k<8;k++){e[n++]=0;e[n++]=0x90;e[n++]=(u8)(60+k);e[n++]=127;}
        for(k=0;k<7;k++){e[n++]=0;e[n++]=0x91;e[n++]=(u8)(48+k);e[n++]=127;}
        e[n++]=2;e[n++]=0x90;e[n++]=70;e[n++]=127;e[n++]=4;e[n++]=0xFF;e[n++]=0x2F;e[n++]=0;
        setup();bank_with(0,0,i?0:10,i?10:0);SsSetReservedVoice(15);
        seq(AT,e,(u32)n,60,1000000);EQ(SsSeqOpen(AT,0),0);SsSeqPlay(0,1,1);ticks(3);
        EQ(pc_snd_seq_voice(i?0:8,&p),1);EQ(p.pitch,semis(10));
        EQ(pc_snd_seq_voice(i?8:0,&p),1);EQ(p.pitch,i?semis(-12):semis(0));
    }
    /* r2_prio_b: 15 voices at priority 10, a priority-0 note (program 5) is dropped */
    {
        u8 e[96];
        int n=0,k;
        for(k=0;k<15;k++){e[n++]=0;e[n++]=0x90;e[n++]=(u8)(60+k);e[n++]=127;}
        e[n++]=2;e[n++]=0xC1;e[n++]=5;e[n++]=0;e[n++]=0x91;e[n++]=50;e[n++]=127;e[n++]=4;e[n++]=0xFF;e[n++]=0x2F;e[n++]=0;
        setup();bank_with(0,0,10,0);SsSetReservedVoice(15);
        seq(AT,e,(u32)n,60,1000000);EQ(SsSeqOpen(AT,0),0);SsSeqPlay(0,1,1);ticks(3);
        for(k=0;k<15;k++){EQ(pc_snd_seq_voice(k,&p),1);EQ(p.pitch,semis(k));}
    }
    r2_reset();
}
void pc_sndtest_sequences(void) {
    timing_and_voices();pitches_ranges_controls();controls_repeats_sep();bounds_and_allocator();
    table_limits_and_reset();invalid_ids_and_modes();api_records();
    global_event_cap();event_cap_fairness();allocation();r2_fixtures();wide_volume_bytes();reverb_eon_order();
}

#ifdef _WIN32
int pc_sndtest_child(const char *name) {
    if (strcmp(name, "negative-access") != 0) return 10;
    setup();sep(AT,short_events,sizeof(short_events),2);
    if (SsSepOpen(AT,0,2) != 0) return 11;
    SsSepPlay(INT16_MIN,0,1,1);
    _SsSndPlay_8007013c(INT16_MIN,0);
    return SsIsEos(INT16_MIN,0) != 0;
}
#endif
