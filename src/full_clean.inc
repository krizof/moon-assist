// Optional completion mode. Never started or resumed by configuration/load.
// CommitRegion is the game's own region completion path, also used by its dev tool.
// It updates dust visibility, remaining amounts, progress, meshes and notifications.
// No raw save edits; no DevTools toggle; no direct achievement or inventory calls.
enum { FC_IDLE,FC_RUNNING,FC_PAUSED,FC_DONE,FC_ERROR };
static int fullCleanState,fullCleanCommand,fullCleanPanel,fullCleanConfirm;
static int fullCleanCursor,fullCleanTotal,fullCleanRemaining,fullCleanApplied;
static P fullCleanWorld,fullCleanArray;
static double fullCleanPollAt,fullCleanNextAt,fullCleanPrevious,fullCleanMs,fullCleanMaxMs;
static void (*commitRegion)(P,int,U8,P,U8,P);
// Joined is true for a remote crew client, not an owner-created Steam lobby.
static U8 (*cleanIsGuest)(P);
static const char *fullCleanReason="";

static void resetFullClean(void){
 fullCleanState=FC_IDLE;fullCleanCommand=fullCleanConfirm=0;
 fullCleanWorld=fullCleanArray=NULL;fullCleanCursor=fullCleanTotal=fullCleanRemaining=fullCleanApplied=0;
 fullCleanPollAt=fullCleanNextAt=fullCleanPrevious=fullCleanMs=fullCleanMaxMs=0;fullCleanReason="";
}
static int fullCleanArrays(P w,P *states,int *count){
 if(!w)return 0;P regions=AT(P,w,MW_Regions),s=AT(P,w,MW_regionStates),remaining=AT(P,w,MW_regionRemaining),gpu=AT(P,w,MW_regionGpu),single=AT(P,w,MW_singleRegion);
 if(!regions||!s||!remaining||!gpu||!single||!AT(P,w,MW_chunks)||!AT(P,w,MW_runtimeSurface))return 0;
 P centers=AT(P,regions,16);if(!centers)return 0;int n=AT(int,s,24);
 if(n<1||n>2000000||AT(int,centers,24)!=n||AT(int,remaining,24)!=n||AT(int,gpu,24)!=n||AT(int,single,24)<1)return 0;
 *states=s;*count=n;return 1;
}
static int fullCleanDirty(P states,int count){int n=0;for(int i=0;i<count;i++)n+=AT(U8,states,32+i)==0;return n;}
static void fullCleanTick(P w){
 double t=now(),interval=fullCleanPrevious?t-fullCleanPrevious:1.0/60.0;fullCleanPrevious=t;
 if(fullCleanWorld&&fullCleanWorld!=w)resetFullClean();
 if(!coopAllowsFullClean()){
  fullCleanConfirm=0;
  if(fullCleanState==FC_RUNNING){fullCleanState=FC_PAUSED;fullCleanReason="Пауза: полная очистка доступна только в одиночку";}
  if(fullCleanCommand==1){fullCleanState=FC_ERROR;fullCleanReason="Очистка доступна на своей Луне без других игроков";}
  fullCleanCommand=0;return;
 }
 if(isLoading(NULL)||!inGame(NULL)){fullCleanCommand=0;fullCleanConfirm=0;return;}
 P states=NULL;int count=0;
 if(!fullCleanArrays(w,&states,&count)){
  if(fullCleanState==FC_RUNNING){fullCleanState=FC_ERROR;fullCleanReason="Данные карты недоступны";}
  fullCleanCommand=0;return;
 }
 if(fullCleanArray&&fullCleanArray!=states){resetFullClean();return;}
 if(fullCleanCommand){
  int command=fullCleanCommand;fullCleanCommand=0;
  if(command==2&&fullCleanState==FC_RUNNING){fullCleanState=FC_PAUSED;note("FULLCLEAN paused applied=%d cursor=%d",fullCleanApplied,fullCleanCursor);}
  else if(command==1&&(fullCleanState==FC_IDLE||fullCleanState==FC_PAUSED||fullCleanState==FC_ERROR)){
   if(!commitRegion||!cleanIsGuest||cleanIsGuest(NULL)){fullCleanState=FC_ERROR;fullCleanReason="Очистка доступна владельцу мира, не гостю";return;}
   if(!fullCleanArray){fullCleanWorld=w;fullCleanArray=states;fullCleanCursor=0;fullCleanApplied=0;fullCleanMs=fullCleanMaxMs=0;}
   fullCleanTotal=count;fullCleanRemaining=fullCleanDirty(states,count);
   fullCleanState=fullCleanRemaining?FC_RUNNING:FC_DONE;fullCleanReason="";fullCleanNextAt=t;fullCleanPollAt=0;
   note("FULLCLEAN manual start/resume dirty=%d total=%d; TURBO max 8 ms / 64 regions per frame",fullCleanRemaining,count);
  }
 }
 if(t>=fullCleanPollAt&&(fullCleanPanel||fullCleanState==FC_RUNNING||fullCleanState==FC_PAUSED)){
  fullCleanPollAt=t+1;fullCleanTotal=count;fullCleanRemaining=fullCleanDirty(states,count);
  if(!fullCleanRemaining&&fullCleanState==FC_RUNNING){fullCleanState=FC_DONE;note("FULLCLEAN finished applied=%d total_ms=%.2f max_region_ms=%.2f",fullCleanApplied,fullCleanMs,fullCleanMaxMs);}
 }
 if(fullCleanState!=FC_RUNNING||t<fullCleanNextAt)return;
 if(cleanIsGuest(NULL)){fullCleanState=FC_PAUSED;fullCleanReason="Пауза: мир принадлежит другому игроку";return;}
 // Avoid catch-up loops after stalls. One game commit cannot be preempted.
 if(interval>0.25){fullCleanNextAt=t+0.05;return;}
 double budget=interval>0.1?0.002:interval>0.05?0.004:0.008;
 int limit=interval>0.1?8:interval>0.05?32:64,done=0,scanned=0;
 double start=now();
 while(fullCleanCursor<count&&done<limit&&scanned<16384&&now()-start<budget){
  int index=fullCleanCursor++;scanned++;
  if(AT(U8,states,32+index)!=0)continue;
  double before=now();commitRegion(w,index,0,NULL,0,NULL);double ms=(now()-before)*1000;
  fullCleanMs+=ms;if(ms>fullCleanMaxMs)fullCleanMaxMs=ms;
  if(AT(U8,states,32+index)==0){fullCleanCursor=index;fullCleanState=FC_ERROR;fullCleanReason="Игра не подтвердила очистку сектора";note("FULLCLEAN stopped: commit did not complete region=%d",index);return;}
  fullCleanApplied++;done++;if(fullCleanRemaining>0)fullCleanRemaining--;
  if(ms>20){fullCleanNextAt=now()+0.1;break;}
 }
 if(fullCleanCursor==count){
  fullCleanRemaining=fullCleanDirty(states,count);
  if(!fullCleanRemaining){fullCleanState=FC_DONE;note("FULLCLEAN finished applied=%d total_ms=%.2f max_region_ms=%.2f",fullCleanApplied,fullCleanMs,fullCleanMaxMs);}
  else{fullCleanCursor=0;fullCleanNextAt=now()+0.1;}
 }
}
