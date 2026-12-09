#include <stdio.h>
#include <assert.h>
#include <string.h>
typedef void *P;typedef unsigned char U8;
#define AT(T,p,o) (*(T*)((U8*)(p)+(o)))
static int loading,playing,joined,lobby,host,effectiveSolo,resets,updates;
static int memberCount=2;
static P fakeList[2],fakeMethod[2];
static P getMembers(P p){(void)p;return fakeList;}
static int getCount(P obj,P mi){assert(obj==fakeList&&mi==fakeMethod);return memberCount;}
static P classMethod(P klass,const char *name,int argc){assert(klass==fakeList&&strcmp(name,"get_Count")==0&&argc==0);return fakeMethod;}
static U8 getLoading(P p){(void)p;return loading;}
static U8 getPlaying(P p){(void)p;return playing;}
static U8 getJoined(P p){(void)p;return joined;}
static U8 getLobby(P p){(void)p;return lobby;}
static U8 getHost(P p){(void)p;return host;}
static U8 (*isLoading)(P)=getLoading,(*inGame)(P)=getPlaying;
static void note(const char *format,...){(void)format;}
static int setLogisticsSolo(int solo){effectiveSolo=solo;return 1;}
#include "../src/coop.inc"
static void invalidateWorldCaches(void){resets++;}
static void changeToGuest(P p,P mi){assert(p==(P)1&&mi==(P)2);updates++;joined=1;lobby=1;host=0;}
static void check(int want,int authority,int extra){
 coopRefresh();assert(coopRole==want);assert(coopAllowsSearch()==authority);
 assert(coopAllowsFullClean()==extra&&effectiveSolo==extra);assert(coopLabel()[0]);
}
int main(void){
 check(COOP_UNKNOWN,0,0);
 fakeList[0]=fakeList;fakeMethod[0]=(P)getCount;
 coopJoined=getJoined;coopInLobby=getLobby;coopIsHost=getHost;coopMembers=getMembers;
 check(COOP_MENU,0,0);
 playing=1;check(COOP_SOLO,1,1);
 int n=resets;check(COOP_SOLO,1,1);assert(resets==n);
 // Steam can give a solo player a lobby; count membership before disabling solo features.
 lobby=host=1;check(COOP_HOST,1,0);
 memberCount=1;check(COOP_SOLO,1,1);
 memberCount=0;check(COOP_UNKNOWN,0,0);
 memberCount=2;check(COOP_HOST,1,0);
 host=0;check(COOP_UNKNOWN,0,0);
 joined=1;check(COOP_GUEST,0,0);
 // A disappearing lobby must not turn a remote world into a locally owned one.
 lobby=0;check(COOP_GUEST,0,0);
 loading=1;check(COOP_UNKNOWN,0,0);
 joined=0;loading=0;check(COOP_SOLO,1,1);
 origCrewUpdate=changeToGuest;hookCrewUpdate((P)1,(P)2);
 assert(updates==1&&coopRole==COOP_GUEST&&!effectiveSolo);
 coopInLobby=NULL;check(COOP_UNKNOWN,0,0);coopInLobby=getLobby;
 // Exhaust all inconsistent/transient combinations: extras only in a known solo world.
 for(int mask=0;mask<32;mask++){
  loading=mask&1;playing=(mask>>1)&1;joined=(mask>>2)&1;lobby=(mask>>3)&1;host=(mask>>4)&1;
  coopRefresh();assert(effectiveSolo==(!loading&&playing&&!joined&&!lobby));
  if(loading||!playing||joined||(!host&&lobby))assert(!coopAllowsSearch());
 }
 puts("PASS: solo/host/guest/menu/loading transitions, mixed-party defaults, missing API, no guest authority, original update exactly once");
}
