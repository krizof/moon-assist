// Native immediate-mode navigation UI. No external assets or additional runtime.
typedef struct {float x,y;} V2;
static void(*drawTexture)(Rect,P,P),(*cursorLock)(int,P),(*cursorVisible)(U8,P),(*eventUse)(P,P);
static P(*whiteTexture)(P),(*currentEvent)(P);
static int(*eventType)(P,P),(*eventButton)(P,P),(*getCursorLock)(P);
static U8(*getCursorVisible)(P),(*loadingScreen)(P);
static V2(*eventMouse)(P,P);
static V3(*getForward)(P,P);
static P navWhite,smallStyle,titleStyle,eventNow;
static int oldLock,oldVisible,mouseClick,navReady;
static V2 mouse;
static const Color BG={.075f,.07f,.085f,.98f},CARD={.17f,.165f,.18f,1},EDGE={.37f,.35f,.37f,1};
static const Color TEXT={1,1,.98f,1},MUTED={.88f,.86f,.83f,1},CYAN={1,.43f,.12f,1},AMBER={1,.67f,.15f,1},PINK={.48f,.73f,.92f,1};
static const Color INK={.12f,.10f,.12f,1},PAPER={.91f,.90f,.86f,1};
static void(*roundTexture)(Rect,P,int,U8,float,Color,float,float,P);
static const float ranges[3]={500,1500,3500};
static V3 cross(V3 a,V3 b){return (V3){a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
static void saveOption(const char*keyName,int value){char b[16];snprintf(b,sizeof(b),"%d",value);WritePrivateProfileStringA("Features",keyName,b,ini);}
static void initNav(void){
 loadingScreen=(void*)(base+RVA_MoonLoadingScreen_get_Active);
 P c=findClass("UnityEngine","GUI");drawTexture=method(c,"DrawTexture",2);roundTexture=typedMethod(c,"DrawTexture",8,6,"System.Single");
 whiteTexture=method(findClass("UnityEngine","Texture2D"),"get_whiteTexture",0);
 c=findClass("UnityEngine","Event");currentEvent=method(c,"get_current",0);eventType=method(c,"get_type",0);eventButton=method(c,"get_button",0);eventMouse=method(c,"get_mousePosition",0);eventUse=method(c,"Use",0);
 c=findClass("UnityEngine","Cursor");cursorLock=method(c,"set_lockState",1);cursorVisible=method(c,"set_visible",1);getCursorLock=method(c,"get_lockState",0);getCursorVisible=method(c,"get_visible",0);
 getForward=method(findClass("UnityEngine","Transform"),"get_forward",0);
 navReady=drawTexture&&whiteTexture&&currentEvent&&eventType&&eventButton&&eventMouse&&eventUse&&cursorLock&&cursorVisible&&getCursorLock&&getCursorVisible&&getForward;
 note("Navigation UI ready=%d",navReady);
}
static void setAtlas(int open){
 if(open==showAtlas)return;if(open&&(!navReady||!world||!walker||isLoading(NULL)))return;
 if(open){oldLock=getCursorLock(NULL);oldVisible=getCursorVisible(NULL);showAtlas=1;cursorLock(0,NULL);cursorVisible(1,NULL);}
 else{showAtlas=0;fullCleanConfirm=0;if(navReady){cursorLock(oldLock,NULL);cursorVisible(oldVisible,NULL);}}
}
static int inside(Rect r){return mouse.x>=r.x&&mouse.y>=r.y&&mouse.x<=r.x+r.w&&mouse.y<=r.y+r.h;}
static void fill(Rect r,Color c){guiColor(c,NULL);drawTexture(r,navWhite,NULL);}
static void outline(Rect r,Color c){fill((Rect){r.x,r.y,r.w,1},c);fill((Rect){r.x,r.y+r.h-1,r.w,1},c);fill((Rect){r.x,r.y,1,r.h},c);fill((Rect){r.x+r.w-1,r.y,1,r.h},c);}
typedef struct {char value[400];P text;uintptr_t handle;} NavString;
static NavString navStrings[512];
static P navString(const char*s){unsigned h=2166136261u;for(const unsigned char*p=(const unsigned char*)s;*p;p++)h=(h^*p)*16777619u;NavString*e=&navStrings[h&511];if(e->text&&!strcmp(s,e->value))return e->text;P value=stringNew(s);if(strlen(s)>=sizeof(e->value))return value;uintptr_t handle=gcHandleNew(value,0);if(e->handle)gcHandleFree(e->handle);strcpy(e->value,s);e->text=value;e->handle=handle;return value;}
static void txt(float x,float y,float w,const char*s,Color c,int size){guiColor(c,NULL);guiLabel3((Rect){x,y,w,size==2?36:25},navString(s),size==2?titleStyle:size==0?smallStyle:textStyle,NULL);}
static void rounded(Rect r,Color c,float radius){if(roundTexture){guiColor((Color){1,1,1,1},NULL);roundTexture(r,navWhite,0,1,0,c,0,radius,NULL);}else fill(r,c);}
static void card(Rect r){rounded(r,EDGE,10);rounded((Rect){r.x+1,r.y+1,r.w-2,r.h-2},CARD,9);}
static void hazard(float x,float y,float h){for(float k=0;k<h;k+=22){fill((Rect){x,y+k,5,fminf(12,h-k)},CYAN);}}
static void disc(float x,float y,float r,Color c){rounded((Rect){x-r,y-r,2*r,2*r},c,r);}
static void flagIcon(float x,float y,float z,Color c){fill((Rect){x-z,y-z,z*.45f,z*2.5f},c);fill((Rect){x-z,y-z,z*2.1f,z*1.25f},c);}

static int button(Rect r,const char*s,int active){int hover=showAtlas&&inside(r);rounded(r,active?CYAN:hover?(Color){.30f,.28f,.28f,1}:EDGE,7);if(!active)rounded((Rect){r.x+1,r.y+1,r.w-2,r.h-2},hover?(Color){.25f,.23f,.24f,1}:CARD,6);txt(r.x+12,r.y+7,r.w-18,s,active?INK:TEXT,0);if(mouseClick&&hover){eventUse(eventNow,NULL);mouseClick=0;return 1;}return 0;}
static int visibleTarget(Target*t){return (mapFound||!t->raised)&&(mapFilter==0||(mapFilter==1&&!t->kind)||(mapFilter==2&&t->kind));}
static void selectTarget(int i){selected=i;targetKind=targets[i].kind;note("Selected via map index=%d kind=%d",i,targetKind);}
static void point(float x,float y,Target*t,int sel,float size){Color c=t->raised?MUTED:sel?AMBER:t->kind?PINK:TEXT;if(sel){disc(x,y,size+7,AMBER);disc(x,y,size+5,BG);}if(t->kind){disc(x,y,size+1,c);disc(x,y,size*.45f,BG);}else flagIcon(x,y,size,c);}
static void mapXY(V3 d,Rect r,float*x,float*y){*x=r.x+r.w*(.5f+atan2f(d.z,d.x)/6.283185307f);*y=r.y+r.h*(.5f-asinf(fminf(1,fmaxf(-1,d.y)))/3.141592654f);}
#include "coverage_map.inc"
static void radar(int width){
 float x=width-304,y=130,cx=x+136,cy=y+160,radius=108,range=ranges[rangeIndex];char b[200];
 rounded((Rect){x-2,y-2,276,366},EDGE,15);rounded((Rect){x,y,272,362},BG,14);
 rounded((Rect){x+12,y+12,248,32},PAPER,5);txt(x+24,y+17,170,"ЛУННЫЙ НАВИГАТОР",INK,0);snprintf(b,sizeof(b),"%.1f км",range/1000);txt(x+200,y+17,65,b,INK,0);
 disc(cx,cy,radius+5,EDGE);disc(cx,cy,radius+3,CYAN);disc(cx,cy,radius+1,(Color){.12f,.115f,.135f,1});
 fill((Rect){cx-radius+7,cy,2*radius-14,1},EDGE);fill((Rect){cx,cy-radius+7,1,2*radius-14},EDGE);
 for(int j=0;j<48;j++){float a=j*6.283185307f/48;fill((Rect){cx+cosf(a)*radius*.5f,cy+sinf(a)*radius*.5f,1,1},EDGE);}
 txt(cx-4,cy-radius-2,15,"^",TEXT,0);
 V3 forward={0,0,1};P cam=cameraMain(NULL);if(cam)forward=getForward(getTransform(cam,NULL),NULL);
 forward=unit((V3){forward.x-playerDirection.x*dot(forward,playerDirection),forward.y-playerDirection.y*dot(forward,playerDirection),forward.z-playerDirection.z*dot(forward,playerDirection)});V3 right=unit(cross(playerDirection,forward));
 for(int i=0;i<targetCount;i++){Target*t=&targets[i];int sel=i==selected;if(!visibleTarget(t)&&!sel)continue;float cosine=fminf(1,fmaxf(-1,dot(playerDirection,t->direction))),angle=acosf(cosine),distance=angle*moonRadius;if(distance>range&&!sel)continue;
  float sine=sqrtf(fmaxf(.000001f,1-cosine*cosine));float r=fminf(distance/range,1)*(radius-10);
  float px=cx+dot(t->direction,right)/sine*r,py=cy-dot(t->direction,forward)/sine*r;point(px,py,t,sel,sel?3:2.5f);
 }
 disc(cx,cy,7,CYAN);txt(cx-5,cy-12,20,"^",INK,1);
 fill((Rect){x+16,y+282,240,1},EDGE);
 if(selected>=0){Target*t=&targets[selected];txt(x+18,y+290,230,t->name,AMBER,1);snprintf(b,sizeof(b),"%.0f м  /  %s",t->distance,t->kind?"МЕСТО":"ФЛАГ");txt(x+18,y+315,235,b,TEXT,0);}
 else txt(x+18,y+298,235,"Все цели найдены",TEXT,1);
 txt(x+18,y+339,240,"F5  АТЛАС     F3  МАСШТАБ",MUTED,0);
}
#include "full_clean_ui.inc"
static void atlas(int width,int height){
 float w=fminf(1180,width-48),h=fminf(710,height-80),x=(width-w)/2,y=(height-h)/2;char b[400];
 fill((Rect){0,0,width,height},(Color){.02f,.015f,.03f,.8f});rounded((Rect){x-2,y-2,w+4,h+4},EDGE,14);rounded((Rect){x,y,w,h},BG,12);hazard(x+8,y+15,h-30);
 txt(x+28,y+20,500,"ЛУННЫЙ АТЛАС",TEXT,2);snprintf(b,sizeof(b),"MOON ASSIST   /   %s",coopLabel());txt(x+29,y+58,620,b,MUTED,0);
 if(button((Rect){x+w-154,y+24,126,36},"Закрыть · F5",0))setAtlas(0);
 if(button((Rect){x+w-350,y+24,182,36},fullCleanPanel?"Вернуться к атласу":"Полная очистка",fullCleanPanel)){fullCleanPanel=!fullCleanPanel;fullCleanConfirm=0;fullCleanPollAt=0;}
 if(fullCleanPanel){drawFullClean(x,y,w,h);return;}
 float left=x+28,top=y+100,side=276,mapX=left+side+24,mapW=w-side-80;
 card((Rect){left,top,side,92});txt(left+16,top+12,240,"НАЙДЕНО",MUTED,0);snprintf(b,sizeof(b),"%d / %d",flagsFound+sitesFound,flagsTotal+sitesTotal);txt(left+16,top+32,230,b,TEXT,2);
 fill((Rect){left+16,top+77,side-32,3},EDGE);fill((Rect){left+16,top+77,(side-32)*(flagsFound+sitesFound)/(float)(flagsTotal+sitesTotal?flagsTotal+sitesTotal:1),3},CYAN);
 card((Rect){left,top+104,side,140});txt(left+16,top+116,230,"ВЫБРАННАЯ ЦЕЛЬ",MUTED,0);
 if(selected>=0){Target*t=&targets[selected];txt(left+16,top+141,side-28,t->name,AMBER,1);snprintf(b,sizeof(b),"%.0f м по поверхности",t->distance);txt(left+16,top+166,side-28,b,TEXT,0);txt(left+16,top+190,side-28,t->kind?"Место интереса":"Флаг страны",MUTED,0);}else txt(left+16,top+150,230,"Выбери точку на карте",TEXT,0);
 if(button((Rect){left,top+256,134,36},"Ближний флаг",targetKind==0))choose(0,0);
 if(button((Rect){left+142,top+256,134,36},"Ближнее место",targetKind==1))choose(1,0);
 if(button((Rect){left,top+302,side,36},autoNext?"Автовыбор следующей: ВКЛ":"Автовыбор следующей: ВЫКЛ",autoNext))autoNext=!autoNext;
 if(button((Rect){left,top+348,134,36},"Мини-карта",miniMap)){miniMap=!miniMap;saveOption("MiniMap",miniMap);}
 if(button((Rect){left+142,top+348,134,36},"Маркеры мира",showMarkers)){showMarkers=!showMarkers;saveOption("Markers",showMarkers);}
 if(button((Rect){left,top+394,side,36},coopAllowsSearch()?(enabled?"Оптимизация роботов: ВКЛ":"Оптимизация роботов: ВЫКЛ"):"Роботы: управляет хост",enabled&&coopAllowsSearch())&&coopAllowsSearch()){enabled=!enabled;cache.world=NULL;saveOption("Optimization",enabled);note("Optimization enabled=%d",enabled);}
 if(button((Rect){left,top+440,side,36},backgroundFullSpeed?"Работа в фоне: до 60 FPS":"Работа в фоне: как в игре",backgroundFullSpeed)){backgroundFullSpeed=!backgroundFullSpeed;saveOption("BackgroundFullSpeed",backgroundFullSpeed);}
 snprintf(b,sizeof(b),"%d роботов / доков  ·  %.0f FPS",robotCount,fps);txt(left,top+490,side,b,TEXT,0);snprintf(b,sizeof(b),"Очистка: %.0f секторов / мин",cleanRate);txt(left,top+514,side,b,MUTED,0);
 snprintf(b,sizeof(b),"Ловцы: %.0f кг · Ленты: x%.0f",catcherCapacity,conveyorMultiplier);txt(left,top+538,side,b,logisticsActive?CYAN:MUTED,0);
 if(!coopSoloExtras(coopRole))txt(left,top+562,side,"Логистика: параметры игры",MUTED,0);
 else if(broken)txt(left,top+562,side,"Проверка: используется оригинал",AMBER,0);
 float bw=(mapW-18)/3;const char*names[3]={"Все находки","Флаги","Места"};for(int j=0;j<3;j++)if(button((Rect){mapX+j*(bw+9),top,bw,36},names[j],mapFilter==j))mapFilter=j;
 Rect map={mapX,top+58,mapW,h-252};card(map);
 P coverage=coverageMap();if(coverage){guiColor((Color){1,1,1,1},NULL);drawTexture((Rect){map.x+2,map.y+2,map.w-4,map.h-4},coverage,NULL);}
 for(int j=1;j<8;j++)fill((Rect){map.x+map.w*j/8,map.y,1,map.h},EDGE);for(int j=1;j<4;j++)fill((Rect){map.x,map.y+map.h*j/4,map.w,1},EDGE);
 int hover=-1;float closest=100;for(int i=0;i<targetCount;i++){Target*t=&targets[i];if(!visibleTarget(t))continue;float px,py;mapXY(t->direction,map,&px,&py);point(px,py,t,i==selected,i==selected?4:3);float ds=(mouse.x-px)*(mouse.x-px)+(mouse.y-py)*(mouse.y-py);if(ds<closest){closest=ds;hover=i;}}
 float px,py;mapXY(playerDirection,map,&px,&py);outline((Rect){px-6,py-6,12,12},TEXT);fill((Rect){px-1,py-5,2,10},TEXT);fill((Rect){px-5,py-1,10,2},TEXT);
 if(hover>=0){Target*t=&targets[hover];snprintf(b,sizeof(b),"%s · %.0f м",t->name,t->distance);float tx=fminf(mouse.x+14,map.x+map.w-260),ty=fminf(mouse.y+14,map.y+map.h-32);fill((Rect){tx,ty,260,30},BG);outline((Rect){tx,ty,260,30},CYAN);txt(tx+8,ty+3,248,b,TEXT,0);if(mouseClick&&inside(map)){selectTarget(hover);eventUse(eventNow,NULL);mouseClick=0;}}
 if(button((Rect){mapX,map.y+map.h+16,210,36},mapFound?"Найденные: показывать":"Найденные: скрывать",mapFound))mapFound=!mapFound;
 txt(mapX+228,map.y+map.h+22,mapW-228,"Нажми на точку, чтобы выбрать цель",MUTED,0);
 txt(mapX,map.y+map.h+61,mapW,"Флажок — страна   Круг — место   Охра — очищенная область",MUTED,0);
}
static P makeStyle(P c,P skin,int size){P(*alloc)(P)=(void*)GetProcAddress((HMODULE)base,"il2cpp_object_new");void(*ctor)(P,P,P)=typedMethod(c,".ctor",1,0,"UnityEngine.GUIStyle");void(*font)(P,int,P)=method(c,"set_fontSize",1);P(*normal)(P,P)=method(c,"get_normal",0);void(*color)(P,Color,P)=method(findClass("UnityEngine","GUIStyleState"),"set_textColor",1);if(!alloc||!ctor)return NULL;P style=alloc(c);ctor(style,skinLabel(skin,NULL),NULL);gcHandleNew(style,0);if(font)font(style,size,NULL);void(*bold)(P,int,P)=method(c,"set_fontStyle",1);if(bold&&size>=17)bold(style,1,NULL);if(normal&&color)color(normal(style,NULL),(Color){1,1,1,1},NULL);return style;}
static void hookGui(P s,P mi){
 origGui(s,mi);if(!guiReady||!navReady||!world||isLoading(NULL)||!inGame(NULL)||loadingScreen(NULL))return;
 if(!navWhite){navWhite=whiteTexture(NULL);gcHandleNew(navWhite,0);P skin=guiSkin(NULL),c=findClass("UnityEngine","GUIStyle");textStyle=makeStyle(c,skin,17);smallStyle=makeStyle(c,skin,14);titleStyle=makeStyle(c,skin,27);if(!navWhite||!textStyle||!smallStyle||!titleStyle){navReady=0;return;}note("Navigation styles initialized");}
 int width=screenWidth(NULL),height=screenHeight(NULL);char b[400];eventNow=currentEvent(NULL);int et=eventType(eventNow,NULL);if(et!=7&&et!=0)return;mouse=eventMouse(eventNow,NULL);mouseClick=showAtlas&&et==0&&eventButton(eventNow,NULL)==0;
 if(showAtlas){cursorLock(0,NULL);cursorVisible(1,NULL);atlas(width,height);tint(1,1,1);return;}
 if(miniMap)radar(width);
 if(showPanel){float x=20,y=94;rounded((Rect){x,y,290,106},BG,9);rounded((Rect){x+10,y+10,270,27},PAPER,4);txt(x+20,y+14,250,"MOON ASSIST   /   F5 АТЛАС",INK,0);snprintf(b,sizeof(b),"%.0f FPS   /   %d РОБОТОВ",fps,robotCount);txt(x+18,y+45,264,b,TEXT,1);snprintf(b,sizeof(b),"Флаги %d/%d   ·   Места %d/%d",flagsFound,flagsTotal,sitesFound,sitesTotal);txt(x+18,y+76,264,b,MUTED,0);}
 P cam=cameraMain(NULL);if(showMarkers&&cam){int shown=0;for(int r=0;r<targetCount;r++){int i=ranked[r];Target*t=&targets[i];if(t->raised||!visibleTarget(t)||(shown>=4&&i!=selected)||dot(playerDirection,t->direction)<.85f)continue;V3 sp=project(cam,scale(t->direction,moonRadius+6),2,NULL);if(sp.z<=0||sp.x<12||sp.x>width-12||sp.y<16||sp.y>height-16)continue;float x=fminf(width-265,fmaxf(8,sp.x-110)),y=height-sp.y;snprintf(b,sizeof(b),"%s · %.0f м",t->name,t->distance);rounded((Rect){x-12,y-2,250,30},(Color){.08f,.07f,.09f,.8f},5);point(x-3,y+12,t,i==selected,3);txt(x+10,y,225,b,i==selected?AMBER:TEXT,0);shown++;}}
 tint(1,1,1);
}
