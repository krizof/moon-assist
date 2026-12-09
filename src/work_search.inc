// Prioritize dirty sectors by true distance, then use the game's unchanged LookAt
// checks (claims, reachable dust, retry timers, and 24-map work budget).
// This replaces repeated graph walks through already-clean sectors.
typedef struct {float distance;int cell;} WorkCandidate;
static WorkCandidate *workHeap;static int workCapacity;
static int(*origNearestHex)(P,U8*,P);
static uint64_t searchCalls;static double searchMs;
static int better(WorkCandidate a,WorkCandidate b){return a.distance<b.distance||(a.distance==b.distance&&a.cell<b.cell);}
static void sift(int at,int n){WorkCandidate v=workHeap[at];for(;;){int child=at*2+1;if(child>=n)break;if(child+1<n&&better(workHeap[child+1],workHeap[child]))child++;if(!better(workHeap[child],v))break;workHeap[at]=workHeap[child];at=child;}workHeap[at]=v;}
#include "spatial_index.inc"
static int hookNearestHex(P robot,U8*blocked,P mi){
 if(!coopAllowsSearch()||!enabled||broken||!ready||!guiReady)return origNearestHex(robot,blocked,mi);
 P w=AT(P,robot,208);if(!w)return origNearestHex(robot,blocked,mi);
 P regions=AT(P,w,MW_Regions),states=AT(P,w,MW_regionStates);if(!regions||!states)return origNearestHex(robot,blocked,mi);
 P centers=AT(P,regions,16);if(!centers)return origNearestHex(robot,blocked,mi);int count=AT(int,centers,24);if(count<=0||count>2000000||AT(int,states,24)!=count)return origNearestHex(robot,blocked,mi);
 *blocked=0;int current=AT(int,robot,332);P map=AT(P,robot,232);
 if(current>=0&&current<count&&!AT(U8,states,32+current)&&AT(int,robot,252)==current&&map){
  P(*cleanable)(P,P)=(void*)(base+RVA_MoonRobotDustMap_CleanableByCell);P d=cleanable(map,NULL);P m=d?classMethod(AT(P,d,0),"TryGetValue",2):NULL;
  if(m){U8(*get)(P,int,int*,P)=AT(P,m,0);int value=0;if(get(d,current,&value,m)&&value>0)return current;}
 }
 if(!ensureSectors(w,centers,count))return origNearestHex(robot,blocked,mi);
 double start=now();P rt=getTransform(robot,NULL),wt=getTransform(w,NULL);if(!rt||!wt)return origNearestHex(robot,blocked,mi);V3 pos=getPosition(rt,NULL),origin=getPosition(wt,NULL);V3 dir=unit((V3){pos.x-origin.x,pos.y-origin.y,pos.z-origin.z});
 refreshSectorMask((U8*)states+32);int n=0;pushWork(&n,(WorkCandidate){sectorBound(0,dir),-1});
 int(*look)(P,int,int*,U8*,P)=(void*)(base+RVA_MoonRobotVacuum_LookAt);int maps=0,result=-1;
 while(n){int cell=nextSector(&n,dir,(U8*)states+32);if(cell<0)break;int r=look(robot,cell,&maps,blocked,NULL);if(r){result=r>0?cell:-1;break;}}
 searchCalls++;searchMs+=(now()-start)*1000;return result;
}
