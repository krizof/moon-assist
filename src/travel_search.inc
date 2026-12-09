#include "travel_core.inc"
static U8 (*origTravelSearch)(int,int,int,int,P);
static void (*staticFieldGet)(P,P);
static P travelClass,travelFields[7];
static int travelEnabled=1,travelBroken,travelCapacity;
static float *travelCost;static int *travelCame,*travelSeen;static TravelEntry *travelHeap;
static uint64_t travelCalls,travelChecks,travelFallbacks;static double travelMs,travelOriginalMs,travelCheckedFastMs;
static int travelScratch(int count){
 if(count<=travelCapacity)return 1;
 float*c=HeapAlloc(GetProcessHeap(),0,(size_t)count*4);int*f=HeapAlloc(GetProcessHeap(),0,(size_t)count*4),*s=HeapAlloc(GetProcessHeap(),0,(size_t)count*4);
 TravelEntry*h=HeapAlloc(GetProcessHeap(),0,((size_t)count*8+1)*sizeof(TravelEntry));
 if(!c||!f||!s||!h){if(c)HeapFree(GetProcessHeap(),0,c);if(f)HeapFree(GetProcessHeap(),0,f);if(s)HeapFree(GetProcessHeap(),0,s);if(h)HeapFree(GetProcessHeap(),0,h);return 0;}
 if(travelCost)HeapFree(GetProcessHeap(),0,travelCost);if(travelCame)HeapFree(GetProcessHeap(),0,travelCame);if(travelSeen)HeapFree(GetProcessHeap(),0,travelSeen);if(travelHeap)HeapFree(GetProcessHeap(),0,travelHeap);
 travelCost=c;travelCame=f;travelSeen=s;travelHeap=h;travelCapacity=count;return 1;
}
static U8 hookTravelSearch(int start,int goal,int width,int height,P mi){
 if(!coopAllowsSearch()||!enabled||broken||!travelEnabled||travelBroken||!ready)return origTravelSearch(start,goal,width,height,mi);
 if(!travelClass){
  travelClass=findClass("MoonCleaners","MoonRobotTravel");
  staticFieldGet=(void*)GetProcAddress((HMODULE)base,"il2cpp_field_static_get_value");
  const char*names[]={"closed","cost","came","seen","stamp","DI","DJ"};
  if(!travelClass||!staticFieldGet){travelBroken=1;return origTravelSearch(start,goal,width,height,mi);}
  for(int i=0;i<7;i++)if(!(travelFields[i]=classField(travelClass,names[i]))){travelBroken=1;return origTravelSearch(start,goal,width,height,mi);}
 }
 int64_t count64=(int64_t)width*height;
 if(width<=0||height<=0||count64<1||count64>1000000||start<0||goal<0||start>=count64||goal>=count64)return origTravelSearch(start,goal,width,height,mi);
 int count=(int)count64,stamp=0;P arrays[6]={0};int fields[]={0,1,2,3,5,6};
 for(int i=0;i<6;i++){staticFieldGet(travelFields[fields[i]],&arrays[i]);if(!arrays[i]||AT(int,arrays[i],24)<(i<4?count:8))return origTravelSearch(start,goal,width,height,mi);}
 staticFieldGet(travelFields[4],&stamp);if(stamp<=0||!travelScratch(count))return origTravelSearch(start,goal,width,height,mi);
 // Plan clears the seen array before Search. Preserve any other caller's seeded state.
 for(int i=0;i<count;i++)if(AT(int,arrays[3],32+i*4)==stamp)return origTravelSearch(start,goal,width,height,mi);
 const int*di=(int*)((U8*)arrays[4]+32),*dj=(int*)((U8*)arrays[5]+32);
 for(int i=0;i<8;i++)if(di[i]<-1||di[i]>1||dj[i]<-1||dj[i]>1)return origTravelSearch(start,goal,width,height,mi);
 double t=now();memset(travelSeen,0,(size_t)count*4);
 int result=travelSolve(start,goal,width,height,(U8*)arrays[0]+32,di,dj,travelCost,travelCame,travelSeen,travelHeap,travelCapacity*8+1);
 double elapsed=(now()-t)*1000;travelCalls++;travelMs+=elapsed;
 if(result<0){travelFallbacks++;return origTravelSearch(start,goal,width,height,mi);}
 int *seen=(int*)((U8*)arrays[3]+32),*came=(int*)((U8*)arrays[2]+32);float*cost=(float*)((U8*)arrays[1]+32);
 if(validate&&(travelChecks<64||travelCalls%128==0)){
  travelCheckedFastMs+=elapsed;t=now();U8 old=origTravelSearch(start,goal,width,height,mi);travelOriginalMs+=(now()-t)*1000;travelChecks++;
  int wrong=result!=old;
  for(int i=0;i<count&&!wrong;i++)if((seen[i]==stamp)!=(travelSeen[i]!=0)||(travelSeen[i]&&(came[i]!=travelCame[i]||cost[i]!=travelCost[i])))wrong=1;
  if(wrong){travelBroken=1;note("Travel search DISABLED: comparison failed start=%d goal=%d grid=%dx%d fast=%d original=%d",start,goal,width,height,result,old);}
  return old;
 }
 for(int i=0;i<count;i++)if(travelSeen[i]){seen[i]=stamp;came[i]=travelCame[i];cost[i]=travelCost[i];}
 return (U8)result;
}
