#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <math.h>
#include <string.h>
typedef void*P;typedef unsigned char U8;typedef struct{float x,y,z;}V3;
typedef struct {float distance;int cell;} WorkCandidate;
static WorkCandidate *workHeap;static int workCapacity;


static int better(WorkCandidate a,WorkCandidate b){return a.distance<b.distance||(a.distance==b.distance&&a.cell<b.cell);}
static void sift(int at,int n){WorkCandidate v=workHeap[at];for(;;){int child=at*2+1;if(child>=n)break;if(child+1<n&&better(workHeap[child+1],workHeap[child]))child++;if(!better(workHeap[child],v))break;workHeap[at]=workHeap[child];at=child;}workHeap[at]=v;}
// Immutable sector positions indexed once; live completion/claim checks remain in the game.
// Best-first traversal produces the same distance order as the exhaustive heap.
typedef struct {V3 lo,hi;int begin,end,left,right,dirty,parent;} SectorNode;
static SectorNode *sectorNodes;
static V3 *sectorPositions;
static int *sectorOrder,sectorNodeCount,sectorCount;
static P sectorWorld,sectorArray;
static U8 *sectorMask;static int *sectorLeaf,sectorMaskReady;
static float axisValue(V3 v,int axis){return axis==0?v.x:axis==1?v.y:v.z;}
static void partitionMedian(int lo,int hi,int middle,int axis){
 while(lo<hi){float pivot=axisValue(sectorPositions[sectorOrder[(lo+hi)/2]],axis);int i=lo,j=hi;
  while(i<=j){while(axisValue(sectorPositions[sectorOrder[i]],axis)<pivot)i++;while(axisValue(sectorPositions[sectorOrder[j]],axis)>pivot)j--;if(i<=j){int t=sectorOrder[i];sectorOrder[i++]=sectorOrder[j];sectorOrder[j--]=t;}}
  if(middle<=j)hi=j;else if(middle>=i)lo=i;else return;
 }
}
static int buildSectorNode(int begin,int end){
 int at=sectorNodeCount++;SectorNode*n=&sectorNodes[at];n->begin=begin;n->end=end;n->left=n->right=n->parent=-1;
 n->lo=(V3){1e30f,1e30f,1e30f};n->hi=(V3){-1e30f,-1e30f,-1e30f};
 for(int i=begin;i<end;i++){V3 v=sectorPositions[sectorOrder[i]];n->lo.x=fminf(n->lo.x,v.x);n->lo.y=fminf(n->lo.y,v.y);n->lo.z=fminf(n->lo.z,v.z);n->hi.x=fmaxf(n->hi.x,v.x);n->hi.y=fmaxf(n->hi.y,v.y);n->hi.z=fmaxf(n->hi.z,v.z);}
 if(end-begin>8){V3 d={n->hi.x-n->lo.x,n->hi.y-n->lo.y,n->hi.z-n->lo.z};int a=d.y>d.x?1:0;if(d.z>axisValue(d,a))a=2;int mid=(begin+end)/2;partitionMedian(begin,end-1,mid,a);n->left=buildSectorNode(begin,mid);n->right=buildSectorNode(mid,end);sectorNodes[n->left].parent=at;sectorNodes[n->right].parent=at;}
 return at;
}
static float sectorBound(int id,V3 p){SectorNode*n=&sectorNodes[id];float x=fmaxf(0,fmaxf(n->lo.x-p.x,p.x-n->hi.x)-.000001f),y=fmaxf(0,fmaxf(n->lo.y-p.y,p.y-n->hi.y)-.000001f),z=fmaxf(0,fmaxf(n->lo.z-p.z,p.z-n->hi.z)-.000001f);return (x*x+y*y)+z*z;}
static void pushWork(int*n,WorkCandidate v){int at=(*n)++;while(at){int p=(at-1)/2;if(!better(v,workHeap[p]))break;workHeap[at]=workHeap[p];at=p;}workHeap[at]=v;}
static WorkCandidate popWork(int*n){WorkCandidate v=workHeap[0];workHeap[0]=workHeap[--*n];if(*n)sift(0,*n);return v;}
static void initSectorMask(void){sectorMaskReady=0;for(int i=0;i<sectorNodeCount;i++)if(sectorNodes[i].left<0)for(int j=sectorNodes[i].begin;j<sectorNodes[i].end;j++)sectorLeaf[sectorOrder[j]]=i;}
static void refreshSectorMask(const U8*states){
 // Compare live bytes every call; only changed cells update their ancestors.
 // No frame/time-based cache, so newly dirty cells are never omitted.
 if(sectorMaskReady){
  if(!memcmp(states,sectorMask,(size_t)sectorCount))return;
  int changes=0;
  for(int begin=0;begin<sectorCount;begin+=64){int length=sectorCount-begin;if(length>64)length=64;
   if(!memcmp(states+begin,sectorMask+begin,(size_t)length))continue;
   for(int j=begin;j<begin+length;j++)if(states[j]!=sectorMask[j]){
    if(++changes>256)goto rebuild;
    int delta=(states[j]==0)-(sectorMask[j]==0);sectorMask[j]=states[j];
    if(delta)for(int node=sectorLeaf[j];node>=0;node=sectorNodes[node].parent)sectorNodes[node].dirty+=delta;
   }
  }return;
 }
 rebuild:
 for(int i=sectorNodeCount-1;i>=0;i--){SectorNode*n=&sectorNodes[i];int dirty=0;if(n->left>=0)dirty=sectorNodes[n->left].dirty+sectorNodes[n->right].dirty;else for(int j=n->begin;j<n->end;j++)dirty+=states[sectorOrder[j]]==0;n->dirty=dirty;}
 memcpy(sectorMask,states,(size_t)sectorCount);sectorMaskReady=1;
}
static int nextSector(int*n,V3 dir,const U8*states){
 while(*n){WorkCandidate v=popWork(n);if(v.cell>=0){if(!states[v.cell])return v.cell;continue;}
  SectorNode*node=&sectorNodes[-v.cell-1];if(!node->dirty)continue;if(node->left>=0){int l=node->left,r=node->right;if(sectorNodes[l].dirty)pushWork(n,(WorkCandidate){sectorBound(l,dir),-l-1});if(sectorNodes[r].dirty)pushWork(n,(WorkCandidate){sectorBound(r,dir),-r-1});}
  else for(int j=node->begin;j<node->end;j++){int cell=sectorOrder[j];if(states[cell])continue;V3 c=sectorPositions[cell];float dx=c.x-dir.x,dy=c.y-dir.y,dz=c.z-dir.z;pushWork(n,(WorkCandidate){(dx*dx+dy*dy)+dz*dz,cell});}
 }return -1;
}

static int compare(const void*av,const void*bv){WorkCandidate a=*(const WorkCandidate*)av,b=*(const WorkCandidate*)bv;return better(a,b)?-1:better(b,a)?1:0;}
static unsigned seed=1;static float rng(void){seed=seed*1664525u+1013904223u;return (seed>>8)/16777216.0f;}
int main(void){int sizes[]={1,2,8,9,1000,163842};for(int k=0;k<6;k++){int count=sizes[k];sectorPositions=malloc(count*sizeof(V3));sectorOrder=malloc(count*sizeof(int));sectorNodes=malloc(count*2*sizeof(SectorNode));workHeap=malloc(count*2*sizeof(WorkCandidate));WorkCandidate*ref=malloc(count*sizeof(WorkCandidate));U8*states=malloc(count);sectorMask=malloc(count);sectorLeaf=malloc(count*sizeof(int));sectorCount=count;
for(int j=0;j<count;j++){V3 v={rng()*2-1,rng()*2-1,rng()*2-1};if(j%13==0)v=(V3){0,1,0};sectorPositions[j]=v;sectorOrder[j]=j;}sectorNodeCount=0;buildSectorNode(0,count);initSectorMask();
for(int q=0;q<10;q++){V3 dir={rng()*2-1,rng()*2-1,rng()*2-1};int rn=0;for(int j=0;j<count;j++){if(q<6)states[j]=q==0?1:q==1?0:rng()<.6f;else if(j==q%count)states[j]=!states[j];if(states[j])continue;V3 c=sectorPositions[j];float x=c.x-dir.x,y=c.y-dir.y,z=c.z-dir.z;ref[rn++]=(WorkCandidate){(x*x+y*y)+z*z,j};}qsort(ref,rn,sizeof(*ref),compare);refreshSectorMask(states);int n=0;pushWork(&n,(WorkCandidate){sectorBound(0,dir),-1});for(int j=0;j<rn;j++){int cell=nextSector(&n,dir,states);if(cell!=ref[j].cell){printf("FAIL N=%d q=%d j=%d got=%d expected=%d\n",count,q,j,cell,ref[j].cell);return 1;}assert(n<count*2);}assert(nextSector(&n,dir,states)==-1);}
printf("PASS N=%d: all clean / dirty / dynamic masks / duplicate ties / exhaustive order\n",count);free(sectorPositions);free(sectorOrder);free(sectorNodes);free(workHeap);free(ref);free(states);free(sectorMask);free(sectorLeaf);}return 0;}
