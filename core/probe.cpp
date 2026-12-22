#include "probe_joint.hpp"
struct Stage{Pairs del;vector<pair<int,Costs>> dif;};
struct Case{
 Snapshot f;Pairs od;vector<Stage> stages;
 Case(string name,int n){
  if(name[0]=='S'){
   vector<Costs> prior(n);
   for(int z=0;z<3;z++){
    auto path="cases/"+name+to_string(z);Snapshot g;load(g,path+".txt");
    if(!z)f=g;
    stages.emplace_back();auto &step=stages.back();
    if(z){
     Snapshot prev;load(prev,"cases/"+name+to_string(z-1)+".txt");
     for(int u=1;u<int(g.g.size());u++)for(auto e:prev.g[u])
      if(none_of(g.g[u].begin(),g.g[u].end(),[&](Edge b){return e.v==b.v;}))step.del.emplace_back(u,e.v);
     assert(prev.m-g.m==I(step.del.size()));
    }
    ifstream in(path+".dense");
    for(int i=0;i<n;i++){
     int s,t,k;in>>s>>t>>k;assert(in);Costs c(k);for(auto& [x,y]:c)in>>x>>y;
     if(!z)od.emplace_back(s,t);else assert(od[i]==Arc(s,t));
     if(!z||c!=prior[i])step.dif.emplace_back(i,c);
     prior[i]=move(c);
    }
   }
  }else{
   ifstream in("cases/"+name+".ref");int N,K,V,M;string tag;in>>tag>>N>>K>>V>>M;
   assert(in&&n<=N&&n>0);road(f,tag);weights(f,name);assert(f.m==M&&int(f.g.size())==V+1);
   for(int i=0;i<N;i++){int s,t;in>>s>>t;if(i<n)od.emplace_back(s,t);}
   stages.resize(K+1);
   for(auto& step:stages){
    int k;in>>k;step.del.resize(k);for(auto &[u,v]:step.del)in>>u>>v;
    in>>k;while(k--){
     int i,w;in>>i>>w;Costs c(w);for(auto &[x,y]:c)in>>x>>y;
     if(i<n)step.dif.emplace_back(i,move(c));
    }
    assert(in);
   }
  }
 }
};
I rss(){ifstream in("/proc/self/statm");I v,r;in>>v>>r;return r*4;}
I peak(){rusage r;getrusage(RUSAGE_SELF,&r);return r.ru_maxrss;}
// Uninterrupted, paired replay on P's incoming old witnesses and shared table.
// Reconstruct the geometric predicates independently from the ordered skyline.
struct Shape{
 vector<Pair> front;vector<int> lost;
 vector<pair<int,int>> runs;
 I area=0,rankarea=0,inside=0,strict=0,largest=0,blocks=0;
 vector<Pair> proj,live;
 Shape(const Front&old,const Snapshot& f,int s,int t){
  for(auto &[c,path]:old){
   int i=front.size();front.push_back(c);bool fail=!check(path,c,f.g,s,t);
   if(fail){
    if(!i||!lost.back())runs.emplace_back(i,i);
    else runs.back().second=i;
   }else live.push_back(c);
   lost.push_back(fail);
  }
  assert(!runs.empty());
  int last=-1;
  for(auto [a,b]:runs){
   proj.emplace_back(b+1==int(front.size())?INF:front[b+1].first,a?front[a-1].second:INF);
   if(last>=0){
    I g=a-last-1;assert(g>=1);
    inside+=g;largest=max(largest,g);blocks+=g>1;strict+=g-1;rankarea+=g*(g-1)/2;
    for(int j=last+1;j<a-1;++j){
     __int128 part=__int128(front[j+1].first-front[j].first)*(front[j].second-front[a-1].second);
     assert(part>0&&part+area<INF);area+=I(part);
    }
   }
   last=b;
  }
  assert((area>0)==bool(strict));
  assert((area>0)==(largest>1));
 }
 I P(I x)const{
  auto it=upper_bound(proj.begin(),proj.end(),Pair{x,INF});
  return it==proj.end()?-INF:it->second;
 }
 I D(I x)const{
  if(x>=proj.back().first)return -INF;
  auto it=upper_bound(live.begin(),live.end(),Pair{x,INF});
  return min(proj[0].second,it==live.begin()?INF:prev(it)->second);
 }
 void audit_windows(const Snapshot&f,int s,int t,const Front&old){
  for(int mode:{2,4}){
   Thresholds w;Front good;assert(w.build(f,s,t,old,good,mode));
   assert(w.tail.size()+1==(mode==2?runs.size():inside+1));
   vector<I> keys{0};
   for(auto [x,y]:front){keys.push_back(x-1);keys.push_back(x);}
   for(I x:keys){
    I p=P(x),d=D(x);assert(p<=d);
    I c=w.advance(x)?w.first.second:-INF;
    assert(c==(mode==2?p:d));
   }
  }
 }
};

int main(int argc,char**argv){
 assert(argc==5);ios::sync_with_stdio(false);cin.tie(nullptr);
 string name=argv[1];int n=stoi(argv[2]); Case test(name,n);
 bool audit=bool(stoi(argv[4])),mainCase=name.find("-check")!=string::npos;
 bool geom=mainCase||n==32;
 auto& od=test.od; auto& f=test.f;groupProbe=true;connectivity=false;policy=4;
 Engine engine(f,od,"bounded");vector<Costs> gold(n);RepairSpace wp,wd,wb;
 ofstream stream((audit?"free/":"micro/")+name+".csv");assert(stream);
 stream<<"z,id,runs,area,box,limit,reachable,d,p,b,dstop,pstop,d_ns,p_ns\n";
 cout<<"z,dirty,retry,scans,arcs,sweeps,reverse,repair_scans\n";
 mt19937 gen(277411);
 for(int z=0;z<int(test.stages.size());++z){
  auto &stage=test.stages[z];for(auto &[i,v]:stage.dif)gold[i]=v;
  f.delta.clear();for(auto [u,v]:stage.del)f.remove(u,v);
  map<int,Front> old;
  if(z)for(int i=0;i<n;i++)if(!alive(engine.F[i],f,od[i]))old.emplace(i,engine.F[i]);
  vector<I> budget(n,-1);allowed=&budget;meter={};
  auto start=engine.scans;int sweep=engine.sweeps;
  engine.beforeRefresh.clear();
  auto hit=engine.step(f,!z);allowed=nullptr;
  cout<<z<<','<<hit.size()<<','<<meter.retry<<','<<meter.scans<<','<<meter.edges<<','<<engine.sweeps-sweep<<','<<meter.reverse<<','<<engine.scans-start<<'\n';
  for(int i=0;i<n;i++)assert(valid(engine.F[i],gold[i],f,od[i].first,od[i].second));
  if(!z)continue;
  assert(hit.size()==old.size());
  for(auto &[i,p]:old){
   auto [s,t]=od[i];int g=engine.group[i];auto& h=engine.beforeRefresh.count(g)?engine.beforeRefresh.at(g):engine.H[g];
   Shape a(p,f,s,t);a.audit_windows(f,s,t,p);
   bool can=!gold[i].empty();int runs=a.runs.size();I L=budget[i];
   I box=(a.front.back().first-a.front[0].first)*(a.front[0].second-a.front.back().second);
   auto output=[&](){stream<<z<<','<<i<<','<<runs<<','<<a.area<<','<<box<<','<<L<<','<<can<<',';};
   if(!audit){
    if(L<0||runs<2)continue;
    vector<I> dt[2];I scans[2]={};int stopped[2]={};
    for(int pair=-1;pair<6;pair++){
     int start=gen()%2;
     for(int rep=0;rep<(pair<0?1:2);rep++)for(int j=0;j<2;j++){
      int k=j^rep^start;auto& w=k?wp:wd;
      I tick=ns();auto r=fastRepair<2>(w,f,s,t,h,p,L,INF,INF,k?2:4);I elapsed=ns()-tick;
      if(pair<0){
       if(!r.restarted)assert(valid(r.paths,gold[i],f,s,t));
       scans[k]=r.exp;stopped[k]=r.restarted;
      }else{
       assert(scans[k]==r.exp&&stopped[k]==r.restarted);
       dt[k].push_back(elapsed);
      }
     }
    }
    for(auto& v:dt)sort(v.begin(),v.end());
    output();stream<<scans[0]<<','<<scans[1]<<",-1,"<<stopped[0]<<','<<stopped[1]<<','<<setprecision(15)<<(dt[0][5]+dt[0][6])/2.0<<','<<(dt[1][5]+dt[1][6])/2.0<<'\n';
    continue;
   }
   if(!geom||(runs==1&&(!mainCase||!can)))continue;
   I B=-1;
   if(mainCase&&can){
    auto ab=fastRepair<2>(wb,f,s,t,h,p,INF,INF,INF,1);assert(valid(ab.paths,gold[i],f,s,t));B=ab.exp;
   }
   if(runs==1){
    auto ad=fastRepair<2>(wd,f,s,t,h,p,INF,INF,INF,4);
    assert(valid(ad.paths,gold[i],f,s,t)&&ad.exp<=B);
    output();stream<<ad.exp<<",-1,"<<B<<",0,0,0,0\n";continue;
   }
   vector<Triple> P,D;
   recorder=&P;auto ap=fastRepair<2>(wp,f,s,t,h,p,INF,INF,INF,2);
   recorder=&D;auto ad=fastRepair<2>(wd,f,s,t,h,p,INF,INF,INF,4);recorder=nullptr;
   assert(!ap.restarted&&!ad.restarted&&valid(ap.paths,gold[i],f,s,t)&&valid(ad.paths,gold[i],f,s,t));
   assert(I(P.size())==ap.exp&&I(D.size())==ad.exp);
   I gone=0,edges=0,dp=0,pp=0;
   size_t pos=0;
   for(auto tr:D){
    auto [v,u,c]=tr;auto lb=h.get(v);
    I X=u+lb.x,Y=c+lb.y;
    auto it=lower_bound(gold[i].begin(),gold[i].end(),Pair{X,0});
    I prior=it==gold[i].begin()?INF:prev(it)->second;
    assert(Y<min(a.D(X),prior));
    if(v>=3&&name.find("Diamond")==0)++dp;
    if(Y>=a.P(X)){++gone;edges+=f.g[v].size();}
    else D[pos++]=tr;
   }
   D.resize(pos);
   if(name.find("Diamond")==0)for(auto [v,u,c]:P)pp+=v>=3;
   sort(D.begin(),D.end());sort(P.begin(),P.end());assert(D==P&&adjacent_find(P.begin(),P.end())==P.end());
   assert(gone==ad.exp-ap.exp&&edges==ad.arcs-ap.arcs);
   assert(a.area||!gone);

   if(B>=0)assert(ad.exp<=B);
   output();stream<<ad.exp<<','<<ap.exp<<','<<B<<",0,0,0,0\n";
  }
 }
}
