// Shared untimed harness. Both cached and current-distance arms below use
// the same pre-update paths. Never supply a completion to a GAP sweep.
#include "prefix.inc"
int main(int argc,char**argv){
 ifstream in(argv[2]);int rounds;in>>rounds;assert(in);
 vector<Snapshot> snaps(rounds+1);auto& b=snaps[0];
 b.g=readG(argv[1],b.r);for(auto& v:b.g)b.m+=v.size();
 for(int z=1;z<=rounds;z++){
  auto& f=snaps[z];f=snaps[z-1];int n;in>>n;f.delta.clear();
  while(n--){int a,c;in>>a>>c;f.remove(a,c);}
 }
 int n;in>>n;
 while(n--){
  int id,s,t;in>>id>>s>>t;assert(s!=t);
  Driver history(s,t,1);
  vector<I> origX,origY;
  for(int z=0;z<=rounds;z++){
   int hit,num;in>>hit>>num;vector<Pair> truth(num);
   for(auto& c:truth)in>>c.first>>c.second;
   assert(in);auto& f=snaps[z];auto& g=f.g;auto& r=f.r;
   auto old=history.F;int calls=history.calls;
   traceSet.clear();history.update(f,z==0,false);
   auto verify=[&](const Front& paths){
    vector<Pair> costs;
    for(auto&[c,p]:paths){assert(check(p,c,g,s,t));costs.push_back(c);}
    assert(costs==truth);
   };
   verify(history.F);if(!z||calls==history.calls)continue;
   assert(hit);
   vector<Pair> lost,live,front;
   for(auto&[c,p]:old)(check(p,c,g,s,t)?live:lost).push_back(c);
   assert(!lost.empty());
   auto all=enumeratePrefixes(g,s,t,front);assert(front==truth);
   auto x=scalar(r,t,false),y=scalar(r,t,true);
   auto dx=history.tc->d,dy=history.tc->l;
   auto nowX=dx,nowY=dy,raised=dy,fullX=dx,fullY=dy;
   if(origX.empty()){origX=scalar(b.r,t,false);origY=scalar(b.r,t,true);}
   I floor=INF;for(auto e:r[t])floor=min(floor,I(e.y));assert(floor<INF);
   for(int v=1;v<int(g.size());v++){
    fullX[v].x=origX[v];fullY[v].y=origY[v];
    assert(dx[v].x<=origX[v]&&dy[v].y<=origY[v]);
    assert(origX[v]<=x[v]&&origY[v]<=y[v]);
    nowX[v].x=x[v];nowY[v].y=y[v];
    if(v!=t)raised[v].y=max(floor,dy[v].y);
    assert(dx[v].x<=x[v]&&raised[v].y<=y[v]);
   }
   // Recover the five actual sets, then classify their differences using
   // the enumerated outputs, with no solver cap or heuristic in enumeration.
   vector<Triple> scans[5];I arcs[5]={};
   for(int m=0;m<5;m++){
    traceSet.clear();
    auto out=solve2(g,r,s,t,m==1?nowX:m==4?fullX:dx,m==1?nowY:m==2?raised:m==4?fullY:dy,old,m==0?FULL:GAP,INF);
    verify(out.paths);arcs[m]=out.arcs;
    auto& v=scans[m];v=traceSet;sort(v.begin(),v.end());
    assert(adjacent_find(v.begin(),v.end())==v.end()&&I(v.size())==out.exp);
   }
   I excluded=0,late=0,stale=0,recovered=0,dead=0,restored=0;
   array<I,5> totals{},weights{};
   for(auto key:all){
    auto [v,a,c]=key;
    auto eligible=[&](I X,I Y){
     for(auto p:lost){
      Pair q{max(X,p.first),max(Y,p.second)};
      if(none_of(live.begin(),live.end(),[&](Pair w){return dom(w,q);}))return true;
     }
     return false;
    };
    auto budget=[&](I K){
     I u=INF;for(auto p:front)if(p.first<=K)u=min(u,p.second);return u;
    };
    I X=a+x[v],Y=c+y[v],P=a+dx[v].x,Q=c+dy[v].y,T=c+raised[v].y;
    bool reach=x[v]<INF;
    bool F=reach&&Y<budget(X);
    bool E=reach&&eligible(X,Y)&&Y<budget(X-1);
    bool B=eligible(P,T)&&T<budget(P-1);
    bool G=eligible(P,Q)&&Q<budget(P-1);
    bool O=origX[v]<INF&&eligible(a+origX[v],c+origY[v])&&c+origY[v]<budget(a+origX[v]-1);
    assert((!E||B)&&(!B||G)&&(!E||O)&&(!O||G));
    int m=0;
    for(bool member:{F,E,B,G,O}){
     assert(member==binary_search(scans[m].begin(),scans[m].end(),key));
     totals[m]+=member;weights[m]+=member*I(g[v].size());m++;
    }
    if(F&&!E){assert(!eligible(X,Y));excluded++;}
    if(E&&!F){assert(budget(X)<=Y&&Y<budget(X-1));late++;}
    if(G&&!E){stale++;dead+=!reach;restored+=F;}
    recovered+=G&&!B;
   }
   for(int m=0;m<5;m++)assert(totals[m]==I(scans[m].size())&&weights[m]==arcs[m]);
   assert(totals[0]-excluded+late==totals[1]&&totals[1]+stale==totals[3]&&totals[2]+recovered==totals[3]);
   cout<<argv[2]<<','<<id<<','<<z<<','<<all.size();
   for(auto i:totals)cout<<','<<i;
   for(auto i:weights)cout<<','<<i;
   cout<<','<<excluded<<','<<late<<','<<stale<<','<<recovered<<','<<dead<<','<<restored<<','<<f.m/4<<'\n';
  }
 }
}
