#include "extra.hpp"
using namespace ext;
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
int main(int argc,char**argv){
 ios::sync_with_stdio(false);cin.tie(nullptr);assert(argc==5);
 string name=argv[1],mode=argv[3];int n=stoi(argv[2]),audit=stoi(argv[4]);
 Case test(name,n);auto &od=test.od;auto &f=test.f;
 vector<Costs> gold(n);



 assert(mode=="tbda"||mode=="plus"||mode=="enh"||mode=="b"||mode=="bo"||mode=="g"||mode=="go"||mode=="a"||mode=="ao");
 groupProbe=false;connectivity=false;
 unique_ptr<Suite> a;
 cout<<"z,deleted,changed,dirty,groups,retry,sweeps,stops,scans,arcs,reverse,discard,cpu_ns,wall_ns,points,reachable,rss,base,peak,visited,raised,freed,repair_scans,id_hash,probes,complete,excluded,probe_edges,late,unreachable,prep_edges,learn,prep_calls,joins,tunes,back_scans\n";
 I base=rss();
 for(int z=0;z<int(test.stages.size());z++){
  auto &step=test.stages[z];
  for(auto &[i,c]:step.dif)gold[i]=c;
  meter={};prepEdges=learn=prepCalls=joins=tunes=revScans=0;int before=a?a->sweeps:0;I work=a?a->scans:0;
  auto wall=Clock::now();I start=ns();
  f.delta.clear();for(auto [u,v]:step.del)f.remove(u,v);
  vector<int> list;
  if(!z)a=make_unique<Suite>(f,od,mode);
  list=a->process(f,!z);
  I elapsed=ns()-start;
  auto duration=chrono::duration_cast<chrono::nanoseconds>(Clock::now()-wall).count();
  auto front=[&](int i)->const Front&{return a->F[i];};
  sort(list.begin(),list.end());
  uint64_t hit=1;for(int v:list)hit=hit*1099511628211ULL+v;
  I points=0,reach=0;
  for(int i=0;i<n;i++){
   if(!valid(front(i),gold[i],f,od[i].first,od[i].second)){cerr<<"Mismatch "<<name<<" "<<i<<" "<<z<<endl;return 2;}
   points+=gold[i].size();reach+=!gold[i].empty();
  }
  cout<<z<<','<<step.del.size()<<','<<step.dif.size()<<','<<list.size()<<','<<meter.groups<<','<<meter.retry<<','<<(a->sweeps-before)<<','<<meter.restarts<<','<<meter.scans<<','<<meter.edges<<','<<meter.reverse<<','<<meter.discard<<','<<elapsed<<','<<duration<<','<<points<<','<<reach<<','<<rss()<<','<<base<<','<<peak()<<','<<meter.visited<<','<<meter.raised<<','<<meter.freed<<','<<(0)<<','<<hit<<','<<meter.probes<<','<<meter.complete<<','<<meter.excluded<<','<<meter.probeEdges<<','<<meter.late<<','<<meter.unreachable<<","<<prepEdges<<","<<learn<<","<<prepCalls<<","<<joins<<","<<tunes<<","<<revScans<<'\n';cout.flush();
 }
}
