#include "joint.hpp"
int main(){
 cout<<"runs,n,M,vertices,edges,front,rule,scans,arcs,diamond,output\n";
 for(int r:{2,3,4,6,8,12,16})for(int n=4;n<=16;n+=2){
  int M=1<<n,s=1,t=2,k=3;
  Snapshot f; f.g.resize(3*n+12+2*(r-2)); f.r.resize(f.g.size());
  auto add=[&](int u,int v,int x,int y){f.g[u].push_back({v,x,y});f.r[v].push_back({u,x,y});++f.m;};
  for(auto [a,b]:Pairs{{1,12},{2,10},{4,8},{6,6},{8,4},{10,2}}){
   add(s,k,M*a-1,M*b);add(k++,t,1,0);
  }
  int root=k++; add(s,root,4*M,6*M);int u=root;
  for(int j=0;j<n;j++){
   int a=k++,b=k++,v=k++;
   add(u,a,1+(1<<j),0);add(u,b,1,1<<j);add(a,v,1,0);add(b,v,1,0);u=v;
  }
  add(u,k,1,4*M);add(k++,t,1,0);add(u,k,4*M-1,0);add(k++,t,1,0);
  int extra=k;
  for(int j=1;j<=2*(r-2);j++){
   add(s,k,10*M+j-1,2*M-j);add(k++,t,1,0);
  }
  assert(2*M>2*(r-2)&&k==int(f.g.size()));
  Scratch a(k);Bound h;a.setup(f.r,t,{s},&h);auto old=a.fresh(f,s,t);
  assert(old.size()==6+2*(r-2)&&h.rx==10*M+2*(r-2)&&h.by==12*M);
  f.remove(s,4);f.remove(s,7);
  Costs gold{{M,12*M},{4*M,8*M},{6*M,6*M},{10*M,2*M}};
  for(int j=1;j<=2*(r-2);j++){
   if(j%2)f.remove(s,extra+j-1);else gold.emplace_back(10*M+j,2*M-j);
  }
  int runs=0;bool was=false;
  for(auto& [c,p]:old){bool fail=!check(p,c,f.g,s,t);runs+=fail&&!was;was=fail;}
  assert(runs==r);
  for(policy=2;policy<=4;policy++){
   vector<Triple> v;recorder=&v;
   RepairSpace ws;auto z=fastRepair<2>(ws,f,s,t,h,old,INF,INF,INF,policy);
   recorder=nullptr;
   assert(!z.restarted&&valid(z.paths,gold,f,s,t));
   I cnt=0;
   for(auto [id,x,y]:v)if(id>=root&&id<=u){
    auto l=h.get(id);assert(4*M<=x+l.x&&x+l.x<6*M&&6*M<=y+l.y&&y+l.y<8*M);
    ++cnt;
   }
   assert(cnt==(policy==2?0:4*M-3));
   cout<<r<<','<<n<<','<<M<<','<<k-1<<','<<f.m<<','<<old.size()<<','<<"-bcod"[policy]<<','<<z.exp<<','<<z.arcs<<','<<cnt<<','<<z.paths.size()<<'\n';
  }
 }
}
