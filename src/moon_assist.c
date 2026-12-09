#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <bcrypt.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>
#include <math.h>
#include "MinHook.h"
#include "build_profile.inc"

// Moon Assist: exact-build native mod. All Unity/IL2CPP calls run on the game's thread.
// Logistics and optional region completion are explicit. No direct achievement unlocks.
typedef void *P;
typedef unsigned char U8;
typedef struct {float x,y,z;} V3;
typedef struct {float x,y,w,h;} Rect;
typedef struct {float r,g,b,a;} Color;
typedef struct {P klass,monitor; int length; wchar_t chars[1];} Str;
typedef struct {int id,group; V3 mouth,up; float distance,groupDistance; double room; U8 full; U8 pad[7];} Spot;
_Static_assert(sizeof(Spot)==56,"CatcherSpot ABI");
#define AT(T,p,o) (*(T*)((U8*)(p)+(o)))
#define MAX_SPOTS 2048
#define MAX_TARGETS 512
static U8 *base;
static HMODULE self,realVersion;
static char root[MAX_PATH],ini[MAX_PATH],logPath[MAX_PATH];
static FILE *logfile;
static int enabled=1,showPanel=1,showMarkers=1,autoNext=1,validate=1;
static int ready=0,guiReady=0,broken=0,selected=-1,targetKind=0,showAtlas=0;
static P world,walker;
static LARGE_INTEGER frequency;
static double lastFrame=0,fps=0,refreshAt=0,logAt=0;
static double fpsWindow=0;static unsigned fpsFrames=0;
static double rateAt=0,rateStart=0,cleanRate=0;static int rateSectors=0;
static uint64_t frames=0,gatherCalls=0,cacheHits=0,checks=0,mismatches=0;
static volatile LONG diagnosticStage,diagnosticActive;
static volatile LONG64 frameHeartbeat;
static double gatherMs=0,originalMs=0;

static P (*stringNew)(const char*);
static P (*classField)(P,const char*);
static int (*fieldOffset)(P);
static P (*domainGet)(void);
static P* (*assemblies)(P,size_t*);
static P (*assemblyImage)(P);
static P (*classFromName)(P,const char*,const char*);
static P (*classMethod)(P,const char*,int);
static const char* (*methodName)(P);
static P (*classMethods)(P,P*);
static P (*methodParam)(P,uint32_t);
static char* (*typeName)(P);
static void (*ilFree)(P);
// Unity 6000.6 uses pointer-sized GC handles (verified against this build's exports).
static uintptr_t (*gcHandleNew)(P,int);
static void (*gcHandleFree)(uintptr_t);
static P (*resolveIcall)(const char*);

static void (*origUpdate)(P,P),(*origDestroy)(P,P),(*origGui)(P,P),(*origWalker)(P,P);
static void (*origGather)(P,V3*,P);
static double (*origKg)(P,int,P);
static P (*cachedPrefix)(P,int,int,P);
static int (*signature)(P,P),(*booked)(P,int,float,P);
static P (*machineOutfeed)(P,P,P);
static float (*pointDistance)(V3*,V3*,P),(*gameTime)(P);
static V3 (*landmarkDirection)(P,int,P);
static U8 (*isRaised)(P,int,P),(*isLoading)(P),(*inGame)(P);
static P (*cameraMain)(P),(*getTransform)(P,P);
static V3 (*getPosition)(P,P),(*project)(P,V3,int,P);
static void (*guiLabel3)(Rect,P,P,P);
static P (*guiSkin)(P),(*skinLabel)(P,P),(*skinBox)(P,P);
static P textStyle,boxStyle;
static int miniMap=1,mapFilter=0,mapFound=0,rangeIndex=1;
static int backgroundFullSpeed=1,backgroundAdjusted;
static int (*getFrameLimit)(P);static void (*setFrameLimit)(int,P);
static void initNav(void),setAtlas(int open);
static U8(*origBlocked)(P,P),(*origMenuBlocked)(P,P);
static U8 hookBlocked(P s,P mi){return showAtlas?1:origBlocked(s,mi);}
static U8 hookMenuBlocked(P s,P mi){return showAtlas?1:origMenuBlocked(s,mi);}

static void guiLabel(Rect r,P text,P mi){guiLabel3(r,text,textStyle,mi);}
static void guiBox(Rect r,P text,P mi){guiLabel3(r,text,boxStyle,mi);}
static void (*guiColor)(Color,P);
static int (*screenWidth)(P),(*screenHeight)(P);

static double now(void){LARGE_INTEGER q;QueryPerformanceCounter(&q);return (double)q.QuadPart/frequency.QuadPart;}
static void note(const char *fmt,...){if(!logfile)return;va_list ap;va_start(ap,fmt);fprintf(logfile,"[%.3f] ",now());vfprintf(logfile,fmt,ap);fputc('\n',logfile);fflush(logfile);va_end(ap);}
#include "logistics.inc"
#include "coop.inc"
static float dot(V3 a,V3 b){return a.x*b.x+a.y*b.y+a.z*b.z;}
static V3 scale(V3 a,float s){return (V3){a.x*s,a.y*s,a.z*s};}
static V3 unit(V3 a){float n=sqrtf(dot(a,a));return n>0.0001f?scale(a,1/n):(V3){0,1,0};}
static int field(P obj,const char *name){if(!obj)return -1;P f=classField(AT(P,obj,0),name);return f?fieldOffset(f):-1;}
static P findClass(const char *ns,const char *name){size_t n=0;P *aa=assemblies(domainGet(),&n);for(size_t i=0;i<n;i++){P c=classFromName(assemblyImage(aa[i]),ns,name);if(c)return c;}return NULL;}
static P method(P c,const char*n,int argc){P m=c?classMethod(c,n,argc):NULL;return m?AT(P,m,0):NULL;}
static P typedMethod(P c,const char*n,int argc,int param,const char *type){P it=NULL,m;while(c&&(m=classMethods(c,&it))){if(strcmp(methodName(m),n))continue;typedef uint32_t (*CountFirst)(P);CountFirst first=(CountFirst)GetProcAddress((HMODULE)base,"il2cpp_method_get_param_count");if(first(m)!=(uint32_t)argc)continue;char *t=typeName(methodParam(m,param));int yes=t&&strcmp(t,type)==0;if(t)ilFree(t);if(yes){ // parameter-count check via class lookup is insufficient for overloads
    typedef uint32_t (*Count)(P);Count count=(Count)GetProcAddress((HMODULE)base,"il2cpp_method_get_param_count");if(count(m)==argc)return AT(P,m,0);
 }}return NULL;}
static void utf8(P s,char *out,int cap){out[0]=0;if(!s)return;int n=AT(int,s,16);if(n<0||n>10000)return;int r=WideCharToMultiByte(CP_UTF8,0,(wchar_t*)((U8*)s+20),n,out,cap-1,NULL,NULL);out[r>0?r:0]=0;}

// Read dictionary layout through runtime metadata, never by assuming .NET-version offsets.
typedef struct {P klass;int entries,count,version;int stride,key,value,hash;} DictLayout;
static DictLayout storageLayout,depotsLayout;
// Cache membership, never quantities: every query reads current kilograms from live entries.
// Dictionary version and backing-array identity invalidate on structural mutations.
#define KG_SLOTS 4096
#define KG_PARTS 64
typedef struct {P dict,array;int version,id,count,index[KG_PARTS];} KgIndex;
static KgIndex kgIndex[KG_SLOTS];
static int dictLayout(P dict,DictLayout *l){
 if(!dict)return 0;if(l->klass==AT(P,dict,0))return l->stride>0;
 memset(l,0,sizeof(*l));l->klass=AT(P,dict,0);l->entries=field(dict,"_entries");if(l->entries<0)l->entries=field(dict,"entries");l->count=field(dict,"_count");if(l->count<0)l->count=field(dict,"count");
 l->version=field(dict,"_version");if(l->version<0)l->version=field(dict,"version");
 if(l->entries<0||l->count<0)return 0;P a=AT(P,dict,l->entries);if(!a)return 0;
 typedef P(*Element)(P);typedef int(*ValueSize)(P,uint32_t*);
 Element element=(Element)GetProcAddress((HMODULE)base,"il2cpp_class_get_element_class");ValueSize size=(ValueSize)GetProcAddress((HMODULE)base,"il2cpp_class_value_size");
 P ec=element(AT(P,a,0));uint32_t align;l->stride=size(ec,&align);
 P k=classField(ec,"key"),v=classField(ec,"value"),h=classField(ec,"hashCode");if(!k||!v||!h){l->stride=0;return 0;}
 l->key=fieldOffset(k)-16;l->value=fieldOffset(v)-16;l->hash=fieldOffset(h)-16;
 if(l->stride<16||l->stride>64||l->key<0||l->value<0){l->stride=0;return 0;}
 note("Dictionary stride=%d entries=%d count=%d key=%d value=%d hash=%d",l->stride,l->entries,l->count,l->key,l->value,l->hash);return 1;
}
static P depotRecord(P w,int id){
 P d=AT(P,w,MW_depots);if(!d)return NULL;static P klass,mi;static U8(*get)(P,int,P*,P);
 if(klass!=AT(P,d,0)){klass=AT(P,d,0);mi=classMethod(klass,"TryGetValue",2);get=mi?AT(P,mi,0):NULL;}
 if(get){P result=NULL;return get(d,id,&result,mi)?result:NULL;}
 if(!dictLayout(d,&depotsLayout))return NULL;P a=AT(P,d,depotsLayout.entries);int n=AT(int,d,depotsLayout.count);if(!a||n<0||n>AT(int,a,24))return NULL;for(int i=0;i<n;i++){U8 *e=(U8*)a+32+i*depotsLayout.stride;if(AT(int,e,depotsLayout.hash)>=0&&AT(int,e,depotsLayout.key)==id)return AT(P,e,depotsLayout.value);}return NULL;
}
static double fastKg(P w,int id,P mi){
 P d=AT(P,w,MW_vehicleStorage);if(!dictLayout(d,&storageLayout))return origKg(w,id,mi);
 P a=AT(P,d,storageLayout.entries);int n=AT(int,d,storageLayout.count);if(!a||n<0||n>AT(int,a,24))return origKg(w,id,mi);
 if(storageLayout.version<0)return origKg(w,id,mi);int version=AT(int,d,storageLayout.version);
 KgIndex *ix=&kgIndex[((unsigned)id*2654435761u)&(KG_SLOTS-1)];
 if(ix->dict!=d||ix->array!=a||ix->version!=version||ix->id!=id){
  P p=cachedPrefix(AT(P,w,MW_catcherPrefixes),id,0,NULL);if(!p)return origKg(w,id,mi);int plen=AT(int,p,16);if(plen<0||plen>128)return origKg(w,id,mi);
  ix->count=0;for(int i=0;i<n;i++){U8*e=(U8*)a+32+i*storageLayout.stride;if(AT(int,e,storageLayout.hash)<0)continue;P key=AT(P,e,storageLayout.key);if(key&&AT(int,key,16)>=plen&&!memcmp((U8*)key+20,(U8*)p+20,plen*2)){if(ix->count>=KG_PARTS){ix->dict=NULL;return origKg(w,id,mi);}ix->index[ix->count++]=i;}}
  ix->dict=d;ix->array=a;ix->version=version;ix->id=id;
 }
 double sum=0;for(int k=0;k<ix->count;k++){int i=ix->index[k];if(i<0||i>=n){ix->dict=NULL;return origKg(w,id,mi);}U8*e=(U8*)a+32+i*storageLayout.stride;P value=AT(P,e,storageLayout.value);if(value)sum+=AT(double,value,24);}
 return sum;
}
static double hookKg(P w,int id,P mi){if(!enabled||broken)return origKg(w,id,mi);double v=fastKg(w,id,mi);static unsigned n=0;if(validate&&(n++<256||n%2048==0)){double old=origKg(w,id,mi);if(fabs(v-old)>1e-7){broken=1;mismatches++;note("DISABLED: kg mismatch id=%d fast=%.12f original=%.12f",id,v,old);return old;}}return v;}
static struct {P world;int signature,count,groupCount;double at;Spot spots[MAX_SPOTS];int groupOf[MAX_SPOTS];U8 outfeedKnown[MAX_SPOTS],outfeedExists[MAX_SPOTS];} cache;
static Spot scratch[MAX_SPOTS];
static float groupDistances[MAX_SPOTS];
static Spot* getSpots(P w,int *n){P l=AT(P,w,MW_catcherSpots);if(!l)return NULL;*n=AT(int,l,24);P a=AT(P,l,16);if(!a||*n<0||*n>MAX_SPOTS||*n>AT(int,a,24))return NULL;return (Spot*)((U8*)a+32);}
static void hookGather(P w,V3 *from,P mi){
 if(!coopAllowsSearch()||!pointDistance||!gameTime){origGather(w,from,mi);return;}
 double start=now();gatherCalls++;int sig=signature(w,NULL),n=0;Spot *out=getSpots(w,&n);
 if(!enabled||broken||!out||cache.world!=w||cache.signature!=sig||cache.count!=n||now()-cache.at>2.0){
  double t=now();origGather(w,from,mi);originalMs+=(now()-t)*1000;out=getSpots(w,&n);
  if(out){cache.world=w;cache.signature=sig;cache.count=n;cache.at=now();memcpy(cache.spots,out,n*sizeof(Spot));
   memset(cache.outfeedKnown,0,sizeof(cache.outfeedKnown));cache.groupCount=0;
   for(int i=0;i<n;i++){int group=-1;for(int j=0;j<i;j++)if(out[j].group==out[i].group){group=cache.groupOf[j];break;}cache.groupOf[i]=group>=0?group:cache.groupCount++;}
  }
 }else{
  float t=gameTime(NULL);memcpy(scratch,cache.spots,n*sizeof(Spot));
  for(int g=0;g<cache.groupCount;g++)groupDistances[g]=INFINITY;
  for(int i=0;i<n;i++){Spot *s=&scratch[i];double kg=hookKg(w,s->id,NULL);s->distance=pointDistance(from,&s->mouth,NULL);s->room=catcherCapacity-kg-(double)((float)booked(w,s->id,t,NULL)*20.0f);s->full=0;if(kg>=catcherCapacity-0.000001){
    if(!cache.outfeedKnown[i]){P rec=depotRecord(w,s->id);if(!rec){origGather(w,from,mi);cache.at=0;gatherMs+=(now()-start)*1000;return;}cache.outfeedExists[i]=machineOutfeed(w,rec,NULL)!=NULL;cache.outfeedKnown[i]=1;}
    s->full=cache.outfeedExists[i];
   }int group=cache.groupOf[i];if(s->distance<groupDistances[group])groupDistances[group]=s->distance;}
  for(int i=0;i<n;i++)scratch[i].groupDistance=groupDistances[cache.groupOf[i]];
  int check=validate&&(checks<128||cacheHits%512==0);
  if(check){origGather(w,from,mi);out=getSpots(w,&n);checks++;for(int i=0;i<n;i++){Spot *a=&scratch[i],*b=&out[i];if(a->id!=b->id||a->group!=b->group||fabs(a->room-b->room)>0.0001||fabsf(a->distance-b->distance)>0.001f||fabsf(a->groupDistance-b->groupDistance)>0.001f||a->full!=b->full){broken=1;mismatches++;note("DISABLED: gather mismatch i=%d id=%d/%d group=%d/%d room=%.8f/%.8f distance=%.4f/%.4f full=%d/%d",i,a->id,b->id,a->group,b->group,a->room,b->room,a->distance,b->distance,a->full,b->full);break;}}}
  if(!broken){memcpy(out,scratch,n*sizeof(Spot));AT(int,AT(P,w,MW_catcherSpots),28)++;cacheHits++;}
 }
 gatherMs+=(now()-start)*1000;
}

typedef struct {int index,kind,raised;V3 direction;float distance;char name[180];} Target;
static Target targets[MAX_TARGETS];static int targetCount,flagsFound,flagsTotal,sitesFound,sitesTotal,robotCount;
static int ranked[MAX_TARGETS];static V3 playerDirection;static float moonRadius=2000;
static void choose(int kind,int cycle){targetKind=kind;int old=selected,best=-1;float distance=1e30f;for(int i=0;i<targetCount;i++){if(targets[i].raised||targets[i].kind!=kind)continue;if(cycle&&old>=0&&targets[i].distance<=targets[old].distance+0.001f)continue;if(targets[i].distance<distance){distance=targets[i].distance;best=i;}}if(best<0&&cycle){choose(kind,0);return;}selected=best;note("Selected target=%d kind=%d",selected,kind);}
static int key(int code){static U8 held[256];SHORT state=GetAsyncKeyState(code);int down=(state&0x8000)!=0;int edge=(down&&!held[code])||((state&1)&&!held[code]);held[code]=down;return edge;}
static void initUnity(void){
 pointDistance=method(findClass("UnityEngine","Vector3"),"Distance",2);gameTime=method(findClass("UnityEngine","Time"),"get_time",0);
 P c=findClass("UnityEngine","Camera");cameraMain=method(c,"get_main",0);project=method(c,"WorldToScreenPoint",2);
 getTransform=method(findClass("UnityEngine","Component"),"get_transform",0);getPosition=method(findClass("UnityEngine","Transform"),"get_position",0);
 c=findClass("UnityEngine","GUI");guiLabel3=typedMethod(c,"Label",3,1,"System.String");guiColor=method(c,"set_color",1);guiSkin=method(c,"get_skin",0);
 c=findClass("UnityEngine","GUISkin");skinLabel=method(c,"get_label",0);skinBox=method(c,"get_box",0);
 c=findClass("UnityEngine","Screen");screenWidth=method(c,"get_width",0);screenHeight=method(c,"get_height",0);
 c=findClass("UnityEngine","Application");getFrameLimit=method(c,"get_targetFrameRate",0);setFrameLimit=method(c,"set_targetFrameRate",1);
 guiReady=guiLabel3&&guiSkin&&skinLabel&&skinBox&&guiColor&&screenWidth&&screenHeight&&cameraMain&&project&&getTransform&&getPosition;
 initNav();
 note("Unity UI ready=%d label=%p projection=%p",guiReady,guiLabel3,project);
}
static void refreshTargets(void){
 if(!world||!guiReady||!walker)return;P transform=getTransform(walker,NULL);if(!transform)return;V3 pos=getPosition(transform,NULL);playerDirection=unit(pos);moonRadius=sqrtf(dot(pos,pos));
 P dd=AT(P,world,MW_depots);robotCount=0;if(dictLayout(dd,&depotsLayout)){P da=AT(P,dd,depotsLayout.entries);int dn=AT(int,dd,depotsLayout.count);if(da&&dn>=0&&dn<=AT(int,da,24))for(int j=0;j<dn;j++){U8*e=(U8*)da+32+j*depotsLayout.stride;if(AT(int,e,depotsLayout.hash)<0)continue;P rec=AT(P,e,depotsLayout.value);if(rec){int k=AT(int,rec,20);if(k==99||k==91||k==92)robotCount++;}}}
 P a=AT(P,world,MW_landmarks);if(!a)return;int n=AT(int,a,24);if(n<0||n>MAX_TARGETS)return;
 if(targetCount!=n){targetCount=n;for(int i=0;i<n;i++){P l=AT(P,a,32+i*8);targets[i].index=i;targets[i].kind=l?AT(U8,l,96):0;if(l)utf8(AT(P,l,24),targets[i].name,sizeof(targets[i].name));targets[i].direction=unit(landmarkDirection(world,i,NULL));}note("Loaded %d landmarks",n);}
 flagsFound=flagsTotal=sitesFound=sitesTotal=0;
 for(int i=0;i<n;i++){Target*t=&targets[i];t->raised=isRaised(world,i,NULL);float cosine=dot(playerDirection,t->direction);t->distance=acosf(fminf(1,fmaxf(-1,cosine)))*moonRadius;if(t->kind){sitesTotal++;sitesFound+=t->raised;}else{flagsTotal++;flagsFound+=t->raised;}ranked[i]=i;}
 for(int i=1;i<n;i++){int v=ranked[i],j=i;while(j>0&&targets[ranked[j-1]].distance>targets[v].distance){ranked[j]=ranked[j-1];j--;}ranked[j]=v;}
 if(autoNext&&(selected<0||targets[selected].raised))choose(targetKind,0);
}
static void hookWalker(P s,P mi){walker=s;origWalker(s,mi);}
#include "work_search.inc"
#include "travel_search.inc"
#include "full_clean.inc"
static void invalidateWorldCaches(void){
 cache.world=NULL;memset(kgIndex,0,sizeof(kgIndex));
 sectorWorld=NULL;targetCount=0;selected=-1;refreshAt=0;
 rateStart=rateAt=cleanRate=0;
}
static void hookDestroy(P s,P mi){if(world==s){resetFullClean();InterlockedExchange(&diagnosticActive,0);setAtlas(0);world=NULL;walker=NULL;sectorWorld=NULL;targetCount=0;selected=-1;cache.world=NULL;rateStart=0;rateAt=0;cleanRate=0;memset(kgIndex,0,sizeof(kgIndex));}origDestroy(s,mi);}
static void hookUpdate(P s,P mi){
 initLogistics();
 coopRefresh();
 world=s;double t=now();if(!fpsWindow)fpsWindow=t;fpsFrames++;if(t-fpsWindow>=1){fps=fpsFrames/(t-fpsWindow);fpsFrames=0;fpsWindow=t;}lastFrame=t;frames++;
 InterlockedExchange64(&frameHeartbeat,(LONG64)GetTickCount64());InterlockedExchange(&diagnosticStage,1);origUpdate(s,mi);InterlockedExchange(&diagnosticStage,2);
 if(!ready){ready=1;initUnity();note("World ready; optimization=%d",enabled);}
 fullCleanTick(s);
 DWORD fgpid=0;GetWindowThreadProcessId(GetForegroundWindow(),&fgpid);if(fgpid==GetCurrentProcessId()){
  if(key(VK_F5))setAtlas(!showAtlas);if(key(VK_F3)){rangeIndex=(rangeIndex+1)%3;}if(key(VK_F6))showPanel=!showPanel;if(key(VK_F7))choose(0,0);if(key(VK_F8))choose(1,0);if(key(VK_F9))choose(targetKind,1);if(key(VK_F10))autoNext=!autoNext;if(key(VK_F11))showMarkers=!showMarkers;if(key(VK_F4)){enabled=!enabled;cache.world=NULL;note("Optimization enabled=%d",enabled);}
 }
 if(t>=refreshAt){refreshAt=t+0.5;refreshTargets();
  if(getFrameLimit&&setFrameLimit&&!isLoading(NULL)&&inGame(NULL)){
   int limit=getFrameLimit(NULL),background=fgpid!=GetCurrentProcessId();
   if(backgroundFullSpeed&&background&&limit==30){setFrameLimit(60,NULL);backgroundAdjusted=1;note("Background frame limit: 30 -> 60");}
   else if(backgroundAdjusted&&(!backgroundFullSpeed||!background)){if(!backgroundFullSpeed&&background&&limit==60)setFrameLimit(30,NULL);backgroundAdjusted=0;}
  }
 }
 if(!isLoading(NULL)&&t>=rateAt){rateAt=t+60;int sectors=AT(int,s,MW_CompletedRegionCount);if(rateStart&&sectors>=rateSectors)cleanRate=(sectors-rateSectors)*60.0/(t-rateStart);rateStart=t;rateSectors=sectors;}
 if(t>=logAt){logAt=t+10;note("BELTS calls=%llu total_ms=%.2f max_ms=%.2f multiplier=%.0f capacity_kg=%.0f active=%d",conveyorCalls,conveyorMs,conveyorMaxMs,conveyorMultiplier,catcherCapacity,logisticsActive);note("FLEET robots=%d search_calls=%llu search_ms=%.2f",robotCount,searchCalls,searchMs);note("TRAVEL calls=%llu checks=%llu fast_ms=%.2f original_check_ms=%.2f fast_check_ms=%.2f fallback=%llu disabled=%d",travelCalls,travelChecks,travelMs,travelOriginalMs,travelCheckedFastMs,travelFallbacks,travelBroken);note("METRICS fps=%.1f frames=%llu gather=%llu cache=%llu checks=%llu mismatches=%llu gather_ms=%.2f original_ms=%.2f landmarks=%d/%d flags=%d/%d sites=%d/%d queue=%d sectors=%d foreground=%d",fps,frames,gatherCalls,cacheHits,checks,mismatches,gatherMs,originalMs,AT(int,s,MW_RaisedLandmarkCount),targetCount,flagsFound,flagsTotal,sitesFound,sitesTotal,AT(int,s,MW_strokeCount),AT(int,s,MW_CompletedRegionCount),fgpid==GetCurrentProcessId());}
 InterlockedExchange(&diagnosticActive,!isLoading(NULL)&&inGame(NULL));InterlockedExchange(&diagnosticStage,0);InterlockedExchange64(&frameHeartbeat,(LONG64)GetTickCount64());
}
static void label(float x,float y,float w,const char*text){guiLabel((Rect){x,y,w,24},stringNew(text),NULL);}
static void tint(float r,float g,float b){guiColor((Color){r,g,b,1},NULL);}

#include "navigation.inc"
static int hashOK(void){char path[MAX_PATH];snprintf(path,sizeof(path),"%sGameAssembly.dll",root);FILE*f=fopen(path,"rb");if(!f)return 0;BCRYPT_ALG_HANDLE alg=NULL;BCRYPT_HASH_HANDLE h=NULL;U8 digest[32],buf[65536];int ok=0;if(BCryptOpenAlgorithmProvider(&alg,BCRYPT_SHA256_ALGORITHM,NULL,0)<0)goto done;if(BCryptCreateHash(alg,&h,NULL,0,NULL,0,0)<0)goto done;size_t n;while((n=fread(buf,1,sizeof(buf),f)))if(BCryptHashData(h,buf,(ULONG)n,0)<0)goto done;if(BCryptFinishHash(h,digest,32,0)<0)goto done;char hex[65];for(int i=0;i<32;i++)sprintf(hex+i*2,"%02x",digest[i]);ok=!strcmp(hex,GAME_ASSEMBLY_SHA256);note("GameAssembly SHA256=%s accepted=%d",hex,ok);done:if(h)BCryptDestroyHash(h);if(alg)BCryptCloseAlgorithmProvider(alg,0);fclose(f);return ok;}
static int hook(unsigned rva,P replacement,P *original){MH_STATUS s=MH_CreateHook(base+rva,replacement,original);if(s!=MH_OK){note("Hook %x failed %d",rva,s);return 0;}MH_QueueEnableHook(base+rva);return 1;}
static void captureHang(void){
 char helper[MAX_PATH],command[MAX_PATH+64];
 snprintf(helper,sizeof(helper),"%sMoonAssist.Diagnostics.exe",root);
 snprintf(command,sizeof(command),"\"%s\" %lu",helper,(unsigned long)GetCurrentProcessId());
 STARTUPINFOA si={0};PROCESS_INFORMATION pi={0};si.cb=sizeof(si);
 si.dwFlags=STARTF_USESHOWWINDOW;si.wShowWindow=SW_HIDE;
 if(CreateProcessA(helper,command,NULL,NULL,FALSE,CREATE_NO_WINDOW,NULL,root,&si,&pi)){
  note("Diagnostic helper started; dump location: LOCALAPPDATA/MoonAssist/Diagnostics. No game state changed.");
  CloseHandle(pi.hThread);CloseHandle(pi.hProcess);
 }else note("Diagnostic helper unavailable: Windows error=%lu",(unsigned long)GetLastError());
}
#define API(var,name) var=(void*)GetProcAddress((HMODULE)base,"il2cpp_" name)
static DWORD WINAPI boot(P unused){
 QueryPerformanceFrequency(&frequency);GetModuleFileNameA(self,root,MAX_PATH);char *slash=strrchr(root,'\\');if(slash)slash[1]=0;snprintf(ini,sizeof(ini),"%sMoonAssist.ini",root);snprintf(logPath,sizeof(logPath),"%sMoonAssist.log",root);logfile=fopen(logPath,"w");
 enabled=GetPrivateProfileIntA("Features","Optimization",1,ini);showPanel=GetPrivateProfileIntA("Features","Panel",1,ini);showMarkers=GetPrivateProfileIntA("Features","Markers",1,ini);miniMap=GetPrivateProfileIntA("Features","MiniMap",1,ini);rangeIndex=GetPrivateProfileIntA("Features","MapRange",1,ini);if(rangeIndex<0||rangeIndex>2)rangeIndex=1;validate=GetPrivateProfileIntA("Safety","Validate",1,ini);
 if(!hashOK()){note("Unsupported build: NO hooks installed");return 0;}
 for(int i=0;i<1200&&!base;i++){base=(U8*)GetModuleHandleA("GameAssembly.dll");if(!base)Sleep(50);}if(!base)return 0;
 API(stringNew,"string_new");API(classField,"class_get_field_from_name");API(fieldOffset,"field_get_offset");API(domainGet,"domain_get");API(assemblies,"domain_get_assemblies");API(assemblyImage,"assembly_get_image");API(classFromName,"class_from_name");API(classMethod,"class_get_method_from_name");API(methodName,"method_get_name");API(classMethods,"class_get_methods");API(methodParam,"method_get_param");API(typeName,"type_get_name");API(ilFree,"free");API(gcHandleNew,"gchandle_new");API(gcHandleFree,"gchandle_free");API(resolveIcall,"resolve_icall");
 signature=(void*)(base+RVA_MoonWorld_get_StructureSignature);cachedPrefix=(void*)(base+RVA_MoonWorld_CachedPrefix);booked=(void*)(base+RVA_MoonWorld_CatchesBooked);machineOutfeed=(void*)(base+RVA_MoonWorld_MachineOutfeed);landmarkDirection=(void*)(base+RVA_MoonWorld_LandmarkDirection);isRaised=(void*)(base+RVA_MoonWorld_IsLandmarkRaised);
 isLoading=(void*)(base+RVA_MoonSession_get_Loading);inGame=(void*)(base+RVA_MoonSession_get_InGame);
 commitRegion=(void*)(base+RVA_MoonWorld_CommitRegion);cleanIsGuest=(void*)(base+RVA_MoonCrew_get_Joined);
 coopJoined=cleanIsGuest;coopInLobby=(void*)(base+RVA_MoonSteamLobby_get_InLobby);coopIsHost=(void*)(base+RVA_MoonSteamLobby_get_IsHost);
 coopMembers=(void*)(base+RVA_MoonSteamLobby_get_Members);
 if(MH_Initialize()!=MH_OK)return 0;
 int ok=hook(RVA_MoonWorld_Update,hookUpdate,(P*)&origUpdate)&&hook(RVA_MoonWorld_OnDestroy,hookDestroy,(P*)&origDestroy)&&hook(RVA_MoonCrewSession_OnGUI,hookGui,(P*)&origGui)&&hook(RVA_MoonWalker_Update,hookWalker,(P*)&origWalker)&&hook(RVA_MoonWorld_GatherCatchers,hookGather,(P*)&origGather)&&hook(RVA_MoonWorld_CatcherKilograms,hookKg,(P*)&origKg)&&hook(RVA_MoonWalker_get_UIBlocked,hookBlocked,(P*)&origBlocked)&&hook(RVA_MoonWalker_get_MenuBlocked,hookMenuBlocked,(P*)&origMenuBlocked)&&hook(RVA_MoonRobotVacuum_NearestHex,hookNearestHex,(P*)&origNearestHex);
 travelEnabled=GetPrivateProfileIntA("Features","TravelSearch",1,ini);
 backgroundFullSpeed=GetPrivateProfileIntA("Features","BackgroundFullSpeed",1,ini);
 ok=ok&&hook(RVA_MoonRobotTravel_Search,hookTravelSearch,(P*)&origTravelSearch)&&hook(RVA_MoonWorld_StepConveyors,hookConveyors,(P*)&origConveyors);
 ok=ok&&hook(RVA_MoonCrewSession_Update,hookCrewUpdate,(P*)&origCrewUpdate);
 if(ok){MH_STATUS st=MH_ApplyQueued();note("Moon Assist 0.9.0; hooks enabled status=%d",st);if(st==MH_OK){ULONGLONG reported=0;int captured=0;for(;;){Sleep(1000);ULONGLONG tick=GetTickCount64(),beat=(ULONGLONG)InterlockedCompareExchange64(&frameHeartbeat,0,0);if(InterlockedCompareExchange(&diagnosticActive,0,0)&&beat&&tick-beat>15000&&tick-reported>30000){reported=tick;note("WATCHDOG: no world frame for %llu ms; stage=%ld (0=outside World.Update, 1=game World.Update, 2=mod post-update). No recovery forced.",tick-beat,InterlockedCompareExchange(&diagnosticStage,0,0));if(!captured){captured=1;captureHang();}}}}}else{note("Incomplete setup: NO hooks enabled");MH_Uninitialize();}return 0;
}

// Forward the standard Windows version API to the actual system library.
static FARPROC ver(const char*n){if(!realVersion){char p[MAX_PATH];GetSystemDirectoryA(p,MAX_PATH);strcat(p,"\\version.dll");realVersion=LoadLibraryA(p);}return realVersion&&realVersion!=self?GetProcAddress(realVersion,n):NULL;}
#define V2(N) uintptr_t proxy_##N(P a,P b){typedef uintptr_t(*F)(P,P);F f=(F)ver(#N);return f?f(a,b):0;}
#define V3(N) uintptr_t proxy_##N(P a,P b,P c){typedef uintptr_t(*F)(P,P,P);F f=(F)ver(#N);return f?f(a,b,c):0;}
#define V4(N) uintptr_t proxy_##N(P a,P b,P c,P d){typedef uintptr_t(*F)(P,P,P,P);F f=(F)ver(#N);return f?f(a,b,c,d):0;}
#define V5(N) uintptr_t proxy_##N(P a,P b,P c,P d,P e){typedef uintptr_t(*F)(P,P,P,P,P);F f=(F)ver(#N);return f?f(a,b,c,d,e):0;}
#define V8(N) uintptr_t proxy_##N(P a,P b,P c,P d,P e,P f0,P g,P h){typedef uintptr_t(*F)(P,P,P,P,P,P,P,P);F f=(F)ver(#N);return f?f(a,b,c,d,e,f0,g,h):0;}
V2(GetFileVersionInfoSizeA) V2(GetFileVersionInfoSizeW) V3(GetFileVersionInfoSizeExA) V3(GetFileVersionInfoSizeExW)
V4(GetFileVersionInfoA) V4(GetFileVersionInfoW) V5(GetFileVersionInfoExA) V5(GetFileVersionInfoExW)
V4(VerQueryValueA) V4(VerQueryValueW) V3(VerLanguageNameA) V3(VerLanguageNameW)
V8(VerFindFileA) V8(VerFindFileW) V8(VerInstallFileA) V8(VerInstallFileW)
BOOL WINAPI DllMain(HINSTANCE h,DWORD reason,P reserved){if(reason==DLL_PROCESS_ATTACH){self=h;DisableThreadLibraryCalls(h);char exe[MAX_PATH];GetModuleFileNameA(NULL,exe,MAX_PATH);char *name=strrchr(exe,'\\');if(!_stricmp(name?name+1:exe,"MoonSweepers.exe")){HANDLE t=CreateThread(NULL,0,boot,NULL,0,NULL);if(t)CloseHandle(t);}}return TRUE;}
