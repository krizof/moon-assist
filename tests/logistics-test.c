#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <assert.h>
typedef void *P;typedef unsigned char U8;
#define AT(T,p,o) (*(T*)((U8*)(p)+(o)))
static U8 *base;
static char ini[MAX_PATH];
static void note(const char *format,...){(void)format;}
static double now(void){LARGE_INTEGER t,f;QueryPerformanceCounter(&t);QueryPerformanceFrequency(&f);return (double)t.QuadPart/f.QuadPart;}
#include "../src/logistics.inc"
static void fresh(void){
 if(base)VirtualFree(base,0,MEM_RELEASE);if(logisticsValues)VirtualFree(logisticsValues,0,MEM_RELEASE);
 logisticsValues=NULL;logisticsInitialized=logisticsActive=0;catcherCapacity=100;conveyorMultiplier=1;
 size_t imageSize=0;for(size_t i=0;i<sizeof(logisticsOperands)/sizeof(*logisticsOperands);i++){
  size_t end=(size_t)logisticsOperands[i].rva+logisticsOperands[i].size;if(end>imageSize)imageSize=end;
 }
 base=VirtualAlloc(NULL,imageSize,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE);assert(base);
 for(size_t i=0;i<sizeof(logisticsOperands)/sizeof(*logisticsOperands);i++){
  const LogisticsOperand *op=&logisticsOperands[i];memcpy(base+op->rva,op->expected,op->size);
 }
}
static void verify(double capacity,float multiplier){
 assert(logisticsActive&&catcherCapacity==capacity&&conveyorMultiplier==multiplier);
 for(size_t i=0;i<sizeof(logisticsOperands)/sizeof(*logisticsOperands);i++){
  const LogisticsOperand *op=&logisticsOperands[i];int32_t displacement;memcpy(&displacement,base+op->rva+op->disp,4);
  U8 *target=base+op->rva+op->size+displacement;
  assert(target==logisticsValues+16*op->kind);
  if(op->kind==0)assert(AT(double,target,0)==capacity);
  if(op->kind==1)assert(AT(double,target,0)==capacity-0.000001);
  if(op->kind==2)assert(AT(float,target,0)==1.1f*multiplier);
  MEMORY_BASIC_INFORMATION m;assert(VirtualQuery(target,&m,sizeof(m))&&m.Protect==PAGE_READONLY);
  for(int j=0;j<op->size;j++)if(j<op->disp||j>=op->disp+4)assert(base[op->rva+j]==op->expected[j]);
 }
}
static unsigned calls;static float received;
static void fakeStep(P w,float dt,P mi){assert(w==(P)17&&mi==(P)19);calls++;received=dt;}
int main(int argc,char **argv){
 assert(argc==2);assert(GetFullPathNameA(argv[1],sizeof(ini),ini,NULL));
 // This test exclusively owns the explicitly supplied scratch INI.
 assert(GetFileAttributesA(ini)==INVALID_FILE_ATTRIBUTES);
 fresh();initLogistics();verify(100,1);assert(setLogisticsSolo(1));verify(100000000,20);initLogistics();verify(100000000,20);
 // Leaving solo must change all operands together without touching storage or stepping belts.
 for(int i=0;i<1000;i++){assert(setLogisticsSolo(0));verify(100,1);assert(setLogisticsSolo(1));verify(100000000,20);}
 assert(calls==0&&conveyorCalls==0);
 fresh();base[logisticsOperands[5].rva]^=1;initLogistics();assert(!logisticsActive&&catcherCapacity==100);
 for(int i=0;i<5;i++)assert(!memcmp(base+logisticsOperands[i].rva,logisticsOperands[i].expected,logisticsOperands[i].size));
 assert(WritePrivateProfileStringA("Logistics","CatcherCapacityKg","100",ini));
 assert(WritePrivateProfileStringA("Logistics","ConveyorSpeedMultiplier","1",ini));fresh();initLogistics();verify(100,1);
 assert(WritePrivateProfileStringA("Logistics","CatcherCapacityKg","nan",ini));
 assert(WritePrivateProfileStringA("Logistics","ConveyorSpeedMultiplier","999",ini));fresh();initLogistics();verify(100,1);assert(setLogisticsSolo(1));verify(100000000,20);
 origConveyors=fakeStep;for(int i=0;i<1000;i++)hookConveyors((P)17,0.016f,(P)19);
 assert(calls==1000&&conveyorCalls==1000&&received==0.016f);
 assert(100000000.0-120.0-20.0*3==99999820.0);
 assert(DeleteFileA(ini));VirtualFree(base,0,MEM_RELEASE);VirtualFree(logisticsValues,0,MEM_RELEASE);
 puts("PASS: 18 exact operands, relocation, read-only values, mismatch/config guards, 1000 solo/coop transitions, 1000 unchanged simulation passes");
 return 0;
}
