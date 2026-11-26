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
static int ensureSectors(P w,P centers,int count){
 if(sectorWorld==w&&sectorArray==centers&&sectorCount==count)return 1;
 V3*pos=HeapAlloc(GetProcessHeap(),0,(size_t)count*sizeof(V3));int*order=HeapAlloc(GetProcessHeap(),0,(size_t)count*sizeof(int));SectorNode*nodes=HeapAlloc(GetProcessHeap(),0,(size_t)count*2*sizeof(SectorNode));WorkCandidate*heap=HeapAlloc(GetProcessHeap(),0,(size_t)count*2*sizeof(WorkCandidate));
 U8*mask=HeapAlloc(GetProcessHeap(),0,(size_t)count);int*leaf=HeapAlloc(GetProcessHeap(),0,(size_t)count*sizeof(int));
 if(!pos||!order||!nodes||!heap||!mask||!leaf){if(pos)HeapFree(GetProcessHeap(),0,pos);if(order)HeapFree(GetProcessHeap(),0,order);if(nodes)HeapFree(GetProcessHeap(),0,nodes);if(heap)HeapFree(GetProcessHeap(),0,heap);if(mask)HeapFree(GetProcessHeap(),0,mask);if(leaf)HeapFree(GetProcessHeap(),0,leaf);return 0;}
 if(sectorPositions)HeapFree(GetProcessHeap(),0,sectorPositions);if(sectorOrder)HeapFree(GetProcessHeap(),0,sectorOrder);if(sectorNodes)HeapFree(GetProcessHeap(),0,sectorNodes);if(workHeap)HeapFree(GetProcessHeap(),0,workHeap);
 if(sectorMask)HeapFree(GetProcessHeap(),0,sectorMask);if(sectorLeaf)HeapFree(GetProcessHeap(),0,sectorLeaf);
 sectorPositions=pos;sectorOrder=order;sectorNodes=nodes;sectorMask=mask;sectorLeaf=leaf;workHeap=heap;workCapacity=count*2;memcpy(pos,(U8*)centers+32,count*sizeof(V3));for(int i=0;i<count;i++)order[i]=i;
 double start=now();sectorNodeCount=0;buildSectorNode(0,count);sectorCount=count;initSectorMask();sectorWorld=w;sectorArray=centers;note("Sector index: %d sectors, %d nodes, %.2f ms",count,sectorNodeCount,(now()-start)*1000);return 1;
}
