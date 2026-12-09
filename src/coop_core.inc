// No network writes. Mixed mod/unmodded crews keep vanilla logistics.
// Joined describes world ownership; InLobby alone does not distinguish a guest.
enum { COOP_UNKNOWN, COOP_MENU, COOP_SOLO, COOP_HOST, COOP_GUEST };
static int coopClassify(int available,int loading,int playing,int joined,int lobby,int host,int members){
 if(!available||loading)return COOP_UNKNOWN;
 if(!playing)return COOP_MENU;
 if(joined)return COOP_GUEST;
 if(lobby){if(!host||members<1)return COOP_UNKNOWN;return members==1?COOP_SOLO:COOP_HOST;}
 return COOP_SOLO;
}
static int coopAuthority(int role){return role==COOP_SOLO||role==COOP_HOST;}
static int coopSoloExtras(int role){return role==COOP_SOLO;}
