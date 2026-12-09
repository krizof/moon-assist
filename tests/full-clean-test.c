#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include "../src/build_profile.inc"
typedef void *P;typedef unsigned char U8;
#define AT(T,p,o) (*(T*)((U8*)(p)+(o)))
static double clockTime=1,commitCost=0.0001;
static int loading,lobby,failedCommit,calls,coopAllowed=1;
static int coopAllowsFullClean(void){return coopAllowed;}
static U8 load(P p){(void)p;return loading;}
static U8 playing(P p){(void)p;return 1;}
static U8 network(P p){(void)p;return lobby;}
static U8 (*isLoading)(P)=load,(*inGame)(P)=playing;
static double now(void){return clockTime;}
static void note(const char *format,...){(void)format;}
#include "../src/full_clean.inc"
static U8 w[3600],regions[64],states[32+4096],centers[32+4096*12],remaining[32+4096*4],gpu[32+4096*16],single[64];
static void commit(P world,int i,U8 empty,P player,U8 skipPay,P method){
 assert(world==w&&i>=0&&i<AT(int,states,24)&&!empty&&!player&&!skipPay&&!method);
 assert(states[32+i]==0);calls++;clockTime+=commitCost;if(!failedCommit)states[32+i]=1;
}
static void fresh(int count){
 resetFullClean();memset(w,0,sizeof(w));memset(states,0,sizeof(states));
 AT(P,w,MW_Regions)=regions;AT(P,w,MW_regionStates)=states;AT(P,w,MW_regionRemaining)=remaining;AT(P,w,MW_regionGpu)=gpu;AT(P,w,MW_singleRegion)=single;
 AT(P,w,MW_chunks)=w;AT(P,w,MW_runtimeSurface)=w;AT(P,regions,16)=centers;
 AT(int,states,24)=AT(int,centers,24)=AT(int,remaining,24)=AT(int,gpu,24)=count;AT(int,single,24)=1;
 calls=loading=lobby=failedCommit=0;coopAllowed=1;commitCost=0.0001;commitRegion=commit;cleanIsGuest=network;clockTime+=1;
}
static void frame(void){clockTime+=1.0/60.0;fullCleanTick(w);}
int main(void){
 fresh(4096);for(int i=0;i<100;i++)frame();assert(calls==0&&fullCleanState==FC_IDLE);
 fullCleanCommand=1;frame();assert(calls>0&&calls<=64&&fullCleanState==FC_RUNNING);
 int before=calls;fullCleanCommand=2;frame();assert(calls==before&&fullCleanState==FC_PAUSED);
 for(int i=0;i<100;i++)frame();assert(calls==before);
 fullCleanCommand=1;frame();assert(calls>before);
 before=calls;clockTime+=1;fullCleanTick(w);assert(calls==before);
 lobby=1;clockTime+=1;frame();assert(fullCleanState==FC_PAUSED&&calls==before);
 fresh(4096);lobby=1;fullCleanCommand=1;frame();assert(calls==0&&fullCleanState==FC_ERROR);
 fresh(4096);coopAllowed=0;fullCleanCommand=1;frame();assert(calls==0&&fullCleanState==FC_ERROR);
 fresh(4096);fullCleanCommand=1;frame();before=calls;coopAllowed=0;frame();assert(calls==before&&fullCleanState==FC_PAUSED);
 coopAllowed=1;for(int i=0;i<100;i++)frame();assert(calls==before&&fullCleanState==FC_PAUSED);
 fullCleanCommand=1;frame();assert(calls>before&&fullCleanState==FC_RUNNING);
 fresh(4096);loading=1;fullCleanCommand=1;frame();loading=0;frame();assert(calls==0&&fullCleanState==FC_IDLE);
 fresh(4096);AT(int,gpu,24)=1;fullCleanCommand=1;frame();assert(calls==0);
 fresh(4096);failedCommit=1;fullCleanCommand=1;frame();assert(calls==1&&fullCleanState==FC_ERROR&&fullCleanCursor==0);frame();assert(calls==1);
 fresh(4096);commitCost=0.0006;fullCleanCommand=1;frame();assert(calls>0&&calls<=14);
 fresh(4096);commitCost=0.030;fullCleanCommand=1;frame();assert(calls==1);frame();assert(calls==1);
 fresh(4096);for(int i=0;i<4096;i+=3)states[32+i]=2;fullCleanCommand=1;
 int frames=0;do{int prev=calls;frame();assert(calls-prev<=64);assert(++frames<10000);}while(fullCleanState!=FC_DONE);
 assert(fullCleanRemaining==0&&calls==4096-1366);for(int i=0;i<4096;i++)assert(states[32+i]==(i%3?1:2));
 fresh(5);memset(states+32,1,5);fullCleanCommand=1;frame();assert(fullCleanState==FC_DONE&&calls==0);
 fresh(20);fullCleanCommand=1;frame();before=calls;U8 other[3600]={0};fullCleanTick(other);assert(fullCleanState==FC_IDLE&&calls==before);
 puts("PASS: manual-only start, pause/resume, no catch-up, load/world guards, solo guard, failed commit, time/call budgets, exact mixed-state completion");
}
