/* DATA-OK: invented records, rows and callback addresses, no game data.
 * Assembly 80114504..801145D0: lhu/sll16/sra25/sh at +38/+3A;
 * signed entry index, 16-byte rows, -1 sentinel, signed opcode dispatch,
 * next opcode reloaded after jalr. Oracle uses signed division rounded down.
 * Child isolation preserves the parent's exact R4 installation and RAM. */
#include "functest.h"
#include "common.h"
#include "ovl/stgrec.h"
#include "memmap.h"
#include "playerpos.h"
#include "scene.h"
#include "runtime.h"
#include "r4.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>
void st00__St00_run_entry_op_list(StgRec *);
extern u32 St00_entry_op_lists[], St00_entry_op_handlers[];
#define REC 0x140010u
#define ROW 0x142010u
#define WIN (sizeof(StgRec)+32)
#define RAM PS1_RAM_SIZE
#define ENTRY_H0 (PS1_KSEG0_BASE + 0x12000u)
#define ENTRY_H1 (PS1_KSEG0_BASE + 0x12004u)
#define ENTRY_H2 (PS1_KSEG0_BASE + 0x12008u)
static unsigned bad, checks, seen, expected_calls, change_next;
static u8 expected[WIN], rows[80];
#define C(e) do { checks++; if (!(e)) { if (bad++ < 8) fprintf(stderr,"entry-list:%d: %s\n",__LINE__,#e); } } while (0)
static void put16(u8 *p, int v) { u16 x=(u16)v; memcpy(p,&x,2); }
static int cell(unsigned v) { int x=v<32768?(int)v:(int)v-65536; return x>=0?x/512:-((-x+511)/512); }
static void cb(unsigned kind,StgRec *r,u8 *p) {
    C((u8 *)r==ps1ram+REC); C(p==ps1ram+ROW+16*seen); C(seen<expected_calls);
    C(kind==(change_next && seen==1?2:seen%3));
    C(memcmp(ps1ram+REC-16,expected,WIN)==0);
    /* PS1-layout: record byte +0x44; next 16-byte row opcode at +0x10. */
    expected[16+0x44]^=(u8)(0x21+kind); ((u8 *)r)[0x44]^=(u8)(0x21+kind);
    if(change_next && seen==0) { p[16]=2; rows[16]=2; }
    seen++;
}
static void h0(StgRec *r,u8 *p) { cb(0,r,p); }
static void h1(StgRec *r,u8 *p) { cb(1,r,p); }
static void h2(StgRec *r,u8 *p) { cb(2,r,p); }
static const Ps1FnEntry entries[]={{ENTRY_H0,(void(*)(void))h0},{ENTRY_H1,(void(*)(void))h1},{ENTRY_H2,(void(*)(void))h2}};
static const char *const names[]={"entry_h0","entry_h1","entry_h2"};
static const Ps1FnTable table={entries,names,3,NULL,0};
static int body(void) {
    u8 *entry=malloc(RAM), *want=malloc(RAM); unsigned v,n,k,slot;
    if(!entry||!want) return 2;
    memcpy(entry,ps1ram,RAM); pc_r4_install(&table);
    St00_entry_op_handlers[0]=ENTRY_H0;St00_entry_op_handlers[1]=ENTRY_H1;St00_entry_op_handlers[2]=ENTRY_H2;
    for(k=0;k<WIN;k++) expected[k]=(u8)(k*37+19);
    memset(rows,0xA5,sizeof(rows)); rows[0]=255; memcpy(ps1ram+ROW,rows,sizeof(rows));
    D_800C1B61[0]=0;St00_entry_op_lists[0]=PS1_KSEG0_BASE+ROW;
    expected_calls=seen=change_next=0;
    for(v=0;v<65536;v++) {
        Player_work_pos[0]=(s16)v;D_800B51C8[0]=(s16)(v^0x9234);
        memcpy(ps1ram+REC-16,expected,WIN);
        put16(expected+16+0x38,cell(v));put16(expected+16+0x3A,cell(v^0x9234));
        st00__St00_run_entry_op_list((StgRec *)(ps1ram+REC));
        C(memcmp(ps1ram+REC-16,expected,WIN)==0); C(seen==0);
    }
    for(slot=0;slot<3;slot++) for(n=1;n<=4;n++) {
        D_800C1B61[0]=(s8)slot;St00_entry_op_lists[slot]=PS1_KSEG0_BASE+ROW;
        memset(rows,0xA5,sizeof(rows)); for(k=0;k<n;k++) rows[k*16]=(u8)(k%3);rows[n*16]=255;
        memcpy(ps1ram+ROW,rows,sizeof(rows)); expected_calls=n;seen=0;change_next=n==2;
        memcpy(ps1ram+REC-16,expected,WIN);
        memcpy(want,ps1ram,RAM);
        st00__St00_run_entry_op_list((StgRec *)(ps1ram+REC));
        memcpy(want+REC-16,expected,WIN);memcpy(want+ROW,rows,sizeof(rows));
        C(seen==n);C(memcmp(ps1ram,want,RAM)==0);
    }
    /* Save/restore checks use the complete entry image, including globals and tables.
     * R4 remains private to this child; fork leaves the parent's installation intact. */
    memcpy(ps1ram,entry,RAM);C(memcmp(ps1ram,entry,RAM)==0);
    free(want);free(entry);return bad?1:0;
}
void functest_st00_St00_run_entry_op_list(void) {
    pid_t pid;int status=-1;u8 *saved=malloc(RAM);
    FT_CHECK(saved!=NULL);if(!saved)return;memcpy(saved,ps1ram,RAM);
    fflush(NULL);pid=fork();FT_CHECK(pid>=0);
    if(pid==0) { int rc=body();fprintf(stderr,"entry-list child: %u checks, %u failures\n",checks,bad);_exit(rc); }
    if(pid>0) { FT_CHECK(waitpid(pid,&status,0)==pid);FT_CHECK(WIFEXITED(status)&&WEXITSTATUS(status)==0); }
    FT_CHECK(memcmp(saved,ps1ram,RAM)==0);free(saved);
}
