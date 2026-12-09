// Exact-build operands, not shared float constants: other machines keep their limits.
// Applied once on the Unity thread before World.Update, never during a belt step.
// No extra simulation passes, spawning, storage writes, or achievement API calls.
static double catcherCapacity=100.0;
static float conveyorMultiplier=1.0f;
static int logisticsInitialized,logisticsActive;
static double logisticsSoloCapacity=100000000.0;
static float logisticsSoloMultiplier=20.0f;
static void (*origConveyors)(P,float,P);
static uint64_t conveyorCalls;
static double conveyorMs,conveyorMaxMs;
typedef struct {unsigned rva;U8 size,disp,kind;U8 expected[16];} LogisticsOperand;
#include "logistics_operands.inc"
static U8 *logisticsValues;

static double logisticsOption(const char *key,double fallback,double low,double high){
 char value[64],*end=NULL;GetPrivateProfileStringA("Logistics",key,"",value,sizeof(value),ini);
 if(!value[0])return fallback;double n=strtod(value,&end);
 if(end==value||*end||!isfinite(n)||n<low||n>high){note("Invalid Logistics.%s: using %.0f",key,fallback);return fallback;}return n;
}
static U8 *allocateLogisticsValues(void){
 uintptr_t origin=(uintptr_t)base&~(uintptr_t)65535;
 // VirtualAlloc only commits an unoccupied page; never replaces another mapping.
 for(uintptr_t delta=65536;delta<0x70000000;delta+=65536){
  uintptr_t candidates[2]={origin+delta,origin>delta?origin-delta:0};
  for(int k=0;k<2;k++)if(candidates[k]>65535){
   MEMORY_BASIC_INFORMATION m;
   if(VirtualQuery((P)candidates[k],&m,sizeof(m))&&m.State==MEM_FREE){
    U8 *p=VirtualAlloc((P)candidates[k],4096,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE);
    if(p)return p;
   }
  }
 }return NULL;
}
static void initLogistics(void){
 if(logisticsInitialized)return;logisticsInitialized=1;
 logisticsSoloCapacity=logisticsOption("CatcherCapacityKg",100000000.0,100.0,100000000.0);
 logisticsSoloMultiplier=(float)logisticsOption("ConveyorSpeedMultiplier",20.0,1.0,20.0);
 // Neutral until ownership and lobby state have been read on the game thread.
 double capacity=100.0;float multiplier=1.0f;
 const int count=sizeof(logisticsOperands)/sizeof(logisticsOperands[0]);
 // Validate the entire set before modifying any instruction.
 for(int i=0;i<count;i++){const LogisticsOperand *op=&logisticsOperands[i];
  if(memcmp(base+op->rva,op->expected,op->size)){note("Logistics unavailable: instruction differs at %x",op->rva);return;}
 }
 U8 *values=allocateLogisticsValues();if(!values){note("Logistics unavailable: near allocation failed");return;}
 AT(double,values,0)=capacity;AT(double,values,16)=capacity-0.000001;
 AT(float,values,32)=1.1f*multiplier;
 int32_t displacements[sizeof(logisticsOperands)/sizeof(logisticsOperands[0])];
 for(int i=0;i<count;i++){const LogisticsOperand *op=&logisticsOperands[i];
  intptr_t distance=(intptr_t)(values+16*op->kind)-(intptr_t)(base+op->rva+op->size);
  if(distance<INT32_MIN||distance>INT32_MAX){VirtualFree(values,0,MEM_RELEASE);note("Logistics unavailable: operand out of range");return;}
  displacements[i]=(int32_t)distance;
 }
 DWORD old;if(!VirtualProtect(values,4096,PAGE_READONLY,&old)){VirtualFree(values,0,MEM_RELEASE);return;}
 // Obtain every affected page before the first write: failure leaves all operands original.
 SYSTEM_INFO info;GetSystemInfo(&info);uintptr_t pageMask=(uintptr_t)info.dwPageSize-1;
 struct {U8 *at;DWORD protection;} pages[64];int pageCount=0;
 for(int i=0;i<count;i++){
  const LogisticsOperand *op=&logisticsOperands[i];
  uintptr_t first=(uintptr_t)(base+op->rva+op->disp)&~pageMask;
  uintptr_t last=(uintptr_t)(base+op->rva+op->disp+3)&~pageMask;
  for(uintptr_t page=first;page<=last;page+=info.dwPageSize){
   int found=0;for(int j=0;j<pageCount;j++)if((uintptr_t)pages[j].at==page)found=1;
   if(found)continue;
   if(pageCount>=64||!VirtualProtect((P)page,info.dwPageSize,PAGE_EXECUTE_READWRITE,&pages[pageCount].protection)){
    for(int j=0;j<pageCount;j++){DWORD unused;VirtualProtect(pages[j].at,info.dwPageSize,pages[j].protection,&unused);}
    VirtualFree(values,0,MEM_RELEASE);note("Logistics unavailable: page protection failed; no operands changed");return;
   }
   pages[pageCount++].at=(U8*)page;
  }
 }
 for(int i=0;i<count;i++){const LogisticsOperand *op=&logisticsOperands[i];memcpy(base+op->rva+op->disp,&displacements[i],4);}
 for(int j=0;j<pageCount;j++){
  DWORD unused;FlushInstructionCache(GetCurrentProcess(),pages[j].at,info.dwPageSize);
  if(!VirtualProtect(pages[j].at,info.dwPageSize,pages[j].protection,&unused))note("Logistics: page protection restore failed");
 }
 logisticsValues=values;catcherCapacity=capacity;conveyorMultiplier=multiplier;logisticsActive=1;
 note("LOGISTICS active capacity_kg=%.0f conveyor_multiplier=%.0f speed_mps=%.6f operands=%d; original simulation pass count",catcherCapacity,conveyorMultiplier,AT(float,values,32),count);
}
static int setLogisticsSolo(int solo){
 if(!logisticsActive)return 0;
 double capacity=solo?logisticsSoloCapacity:100.0;
 float multiplier=solo?logisticsSoloMultiplier:1.0f;
 if(catcherCapacity==capacity&&conveyorMultiplier==multiplier)return 1;
 DWORD old;
 if(!VirtualProtect(logisticsValues,4096,PAGE_READWRITE,&old)){
  note("COOP ERROR: unable to change logistics parameters; effective capacity=%.0f speed=%.0f",catcherCapacity,conveyorMultiplier);return 0;
 }
 AT(double,logisticsValues,0)=capacity;AT(double,logisticsValues,16)=capacity-0.000001;
 AT(float,logisticsValues,32)=1.1f*multiplier;
 catcherCapacity=capacity;conveyorMultiplier=multiplier;
 DWORD ignored;if(!VirtualProtect(logisticsValues,4096,old,&ignored))note("Logistics parameter protection restore failed");
 note("LOGISTICS mode=%s capacity_kg=%.0f conveyor_multiplier=%.0f",solo?"solo":"compatible",capacity,multiplier);
 return 1;
}
static void hookConveyors(P w,float dt,P mi){
 double start=now();origConveyors(w,dt,mi);double elapsed=(now()-start)*1000.0;
 conveyorCalls++;conveyorMs+=elapsed;if(elapsed>conveyorMaxMs)conveyorMaxMs=elapsed;
}
