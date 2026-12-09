// A read-only overview of actual sector completion, not a terrain/pathfinding map.
#define COVER_W 768
#define COVER_H 384
typedef struct {U8 r,g,b,a;} Pixel;
static P coverageTexture,coveragePixels,coverageWorld,coverageCenters;
static int*coverageIndices,coverageCount;
static double coverageAt;
static void (*texturePixels)(P,P,P),(*textureApply)(P,U8,U8,P);
static P coverageMap(void){
 if(!world)return NULL;P regions=AT(P,world,MW_Regions),states=AT(P,world,MW_regionStates);if(!regions||!states)return NULL;P centers=AT(P,regions,16);if(!centers)return NULL;int n=AT(int,centers,24);if(n<1||n>2000000||AT(int,states,24)!=n)return NULL;
 if(!coverageTexture){P c=findClass("UnityEngine","Texture2D"),pixelClass=findClass("UnityEngine","Color32");P(*alloc)(P)=(void*)GetProcAddress((HMODULE)base,"il2cpp_object_new");P(*arrayNew)(P,uintptr_t)=(void*)GetProcAddress((HMODULE)base,"il2cpp_array_new");void(*ctor)(P,int,int,P)=method(c,".ctor",2);texturePixels=method(c,"SetPixels32",1);textureApply=method(c,"Apply",2);if(!alloc||!arrayNew||!ctor||!texturePixels||!textureApply||!pixelClass)return NULL;
  P pixels=arrayNew(pixelClass,COVER_W*COVER_H),texture=alloc(c);if(!pixels||!texture)return NULL;uintptr_t ph=gcHandleNew(pixels,0),th=gcHandleNew(texture,0);(void)ph;(void)th;ctor(texture,COVER_W,COVER_H,NULL);coveragePixels=pixels;coverageTexture=texture;
 }
 if(coverageWorld!=world||coverageCenters!=centers||coverageCount!=n){int*index=HeapAlloc(GetProcessHeap(),0,(size_t)n*sizeof(int));if(!index)return NULL;for(int i=0;i<n;i++){V3 v=unit(AT(V3,centers,32+i*12));int x=(int)((.5f+atan2f(v.z,v.x)/6.283185307f)*(COVER_W-1)),y=(int)((.5f+asinf(fminf(1,fmaxf(-1,v.y)))/3.141592654f)*(COVER_H-1));index[i]=y*COVER_W+x;}
  if(coverageIndices)HeapFree(GetProcessHeap(),0,coverageIndices);coverageIndices=index;coverageWorld=world;coverageCenters=centers;coverageCount=n;coverageAt=0;
 }
 if(now()>=coverageAt){coverageAt=now()+2;Pixel*p=(Pixel*)((U8*)coveragePixels+32);for(int i=0;i<COVER_W*COVER_H;i++)p[i]=(Pixel){37,36,43,255};
  // Splat cleaned sectors only, leaving untouched regions in the dark base colour.
  for(int i=0;i<n;i++){if(!AT(U8,states,32+i))continue;int pos=coverageIndices[i],x=pos%COVER_W,y=pos/COVER_W;for(int dy=-1;dy<=1;dy++)for(int dx=-1;dx<=1;dx++){int yy=y+dy,xx=(x+dx+COVER_W)%COVER_W;if(yy>=0&&yy<COVER_H)p[yy*COVER_W+xx]=(Pixel){135,80,38,255};}}
  texturePixels(coverageTexture,coveragePixels,NULL);textureApply(coverageTexture,0,0,NULL);
 }
 return coverageTexture;
}
