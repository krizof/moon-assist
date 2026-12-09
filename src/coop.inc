#include "coop_core.inc"
static int coopRole=COOP_UNKNOWN;
static U8 (*coopJoined)(P),(*coopInLobby)(P),(*coopIsHost)(P);
static P (*coopMembers)(P);
static int coopMemberCount(void){
 if(!coopMembers)return -1;P members=coopMembers(NULL);if(!members)return -1;
 P klass=AT(P,members,0),mi=classMethod(klass,"get_Count",0);
 if(!mi)return -1;int(*count)(P,P)=AT(P,mi,0);if(!count)return -1;
 int n=count(members,mi);return n>=1&&n<=64?n:-1;
}
static void (*origCrewUpdate)(P,P);
static void invalidateWorldCaches(void);
static void coopRefresh(void){
 int available=coopJoined&&coopInLobby&&coopIsHost&&isLoading&&inGame;
 int role=COOP_UNKNOWN;
 if(available){
  int loading=isLoading(NULL),playing=inGame(NULL);
  int joined=coopJoined(NULL),lobby=coopInLobby(NULL),host=coopIsHost(NULL);
  int members=!loading&&playing&&!joined&&lobby&&host?coopMemberCount():-1;
  role=coopClassify(1,loading,playing,joined,lobby,host,members);
 }
 if(role!=coopRole){
  note("COOP role %d -> %d; authority=%d solo_extras=%d",coopRole,role,coopAuthority(role),coopSoloExtras(role));
  coopRole=role;invalidateWorldCaches();
 }
 // Also runs in menus/loading, before returning to a different world.
 setLogisticsSolo(coopSoloExtras(role));
}
static int coopAllowsSearch(void){return coopAuthority(coopRole);}
static int coopAllowsFullClean(void){return coopSoloExtras(coopRole);}
static const char *coopLabel(void){
 switch(coopRole){
  case COOP_SOLO:return "ОДИНОЧНАЯ ИГРА";
  case COOP_HOST:return "КООП · ХОСТ · СОВМЕСТИМОСТЬ";
  case COOP_GUEST:return "КООП · ГОСТЬ · НАВИГАЦИЯ";
  default:return "ОЖИДАНИЕ СОСТОЯНИЯ МИРА";
 }
}
static void hookCrewUpdate(P session,P mi){
 coopRefresh();origCrewUpdate(session,mi);coopRefresh();
}
