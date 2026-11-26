// Exact MoonRobotTravel.Search rules for build 26682829, in contiguous buffers.
// Costs deliberately use the game's 1.414 / 0.414 (not sqrt(2)).
typedef struct {float priority;int cell;} TravelEntry;
static float travelH(int cell,int width,int gx,int gy){
 int dx=cell%width-gx,dy=cell/width-gy;if(dx<0)dx=-dx;if(dy<0)dy=-dy;
 int small=dx<dy?dx:dy,big=dx>dy?dx:dy;
 float diagonal=(float)small*0.414f;return diagonal+(float)big;
}
static int travelPush(TravelEntry *heap,int *size,int capacity,TravelEntry value){
 if(*size>=capacity)return 0;int at=(*size)++;
 while(at){int parent=(at-1)/2;if(!(value.priority<heap[parent].priority))break;heap[at]=heap[parent];at=parent;}
 heap[at]=value;return 1;
}
static TravelEntry travelPop(TravelEntry *heap,int *size){
 TravelEntry result=heap[0],last=heap[--*size];
 if(*size){int at=0;heap[0]=last;for(;;){int best=at,left=at*2+1,right=left+1;
  if(left<*size&&heap[left].priority<heap[best].priority)best=left;
  if(right<*size&&heap[right].priority<heap[best].priority)best=right;
  if(best==at)break;TravelEntry temp=heap[at];heap[at]=heap[best];heap[best]=temp;at=best;
 }}return result;
}
// -1 means insufficient scratch space; caller uses the untouched original state.
static int travelSolve(int start,int goal,int width,int height,const U8 *closed,const int *di,const int *dj,
 float *cost,int *came,int *seen,TravelEntry *heap,int capacity){
 int size=0,gx=goal%width,gy=goal/width;seen[start]=1;cost[start]=0;came[start]=start;
 if(!travelPush(heap,&size,capacity,(TravelEntry){travelH(start,width,gx,gy),start}))return -1;
 while(size){TravelEntry current=travelPop(heap,&size);int cell=current.cell;if(cell==goal)return 1;
  float bound=cost[cell]+travelH(cell,width,gx,gy);bound+=0.0001f;if(current.priority>bound)continue;
  int x=cell%width,y=cell/width;
  for(int k=0;k<8;k++){int nx=x+di[k],ny=y+dj[k];if(nx<0||ny<0||nx>=width||ny>=height)continue;
   int next=ny*width+nx;if(closed[next])continue;
   if(k>=4&&(closed[y*width+nx]||closed[ny*width+x]))continue;
   float step=k<4?1.0f:1.414f;float candidate=step+cost[cell];
   if(seen[next]&&candidate>=cost[next])continue;
   seen[next]=1;cost[next]=candidate;came[next]=cell;
   float priority=travelH(next,width,gx,gy)+candidate;
   if(!travelPush(heap,&size,capacity,(TravelEntry){priority,next}))return -1;
  }
 }return 0;
}
