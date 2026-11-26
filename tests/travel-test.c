#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
typedef unsigned char U8;
#include "../src/travel_core.inc"
static const int di[]={1,-1,0,0,1,1,-1,-1},dj[]={0,0,1,-1,1,-1,1,-1};
static unsigned seed=123456789;
static unsigned rnd(void){seed=1664525*seed+1013904223;return seed;}
static float oracle(int start,int goal,int w,int h,U8*b){
 float dist[400];U8 done[400]={0};for(int i=0;i<w*h;i++)dist[i]=1e20f;dist[start]=0;
 for(int k=0;k<w*h;k++){int at=-1;for(int i=0;i<w*h;i++)if(!done[i]&&(at<0||dist[i]<dist[at]))at=i;
  if(at<0||dist[at]>=1e20f)break;if(at==goal)return dist[at];done[at]=1;
  int x=at%w,y=at/w;
  for(int j=0;j<8;j++){int nx=x+di[j],ny=y+dj[j];if(nx<0||ny<0||nx>=w||ny>=h)continue;
   int v=ny*w+nx;if(b[v]||(j>=4&&(b[y*w+nx]||b[ny*w+x])))continue;
   float d=dist[at]+(j<4?1.0f:1.414f);if(d<dist[v])dist[v]=d;
  }
 }return 1e20f;
}
int main(void){
 U8 b[400];float cost[400];int came[400],seen[400];TravelEntry heap[3201];
 for(int trial=0;trial<10000;trial++){
  int w=1+rnd()%20,h=1+rnd()%20,n=w*h,start=rnd()%n,goal=rnd()%n;
  for(int i=0;i<n;i++)b[i]=(rnd()%100)<(unsigned)(trial%60);
  memset(seen,0,sizeof(seen));int result=travelSolve(start,goal,w,h,b,di,dj,cost,came,seen,heap,3201);
  float expected=oracle(start,goal,w,h,b);assert(result==(expected<1e20f));
  if(result){assert(fabsf(cost[goal]-expected)<0.001f);int cell=goal,steps=0;
   while(cell!=start){assert(++steps<n);assert(!b[cell]);int from=came[cell],dx=abs(from%w-cell%w),dy=abs(from/w-cell/w);assert(dx<=1&&dy<=1&&dx+dy>0);
    if(dx&&dy){assert(!b[from/w*w+cell%w]);assert(!b[cell/w*w+from%w]);}cell=from;
   }
  }
 }
 memset(b,0,sizeof(b));memset(seen,0,sizeof(seen));assert(travelSolve(0,399,20,20,b,di,dj,cost,came,seen,heap,0)==-1);
 puts("PASS: 10000 randomized grids vs Dijkstra; route validity, blocked corners, unreachable goals, start=goal, degenerate grids and capacity fallback.");
 return 0;
}
