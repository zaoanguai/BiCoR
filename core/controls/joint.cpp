#include "joint.hpp"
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


 string tag=mode;
 int speed=3;
 boundsMode=mode=="current"?CURRENT:(mode=="trivial"?TRIVIAL:PERSISTENT);
 if(boundsMode!=PERSISTENT)mode="d";
 // Connectivity is the delayed policy by default; p110 and eager are controls.
 bool eager=mode=="eager";
 connectivity=true;
 if(eager)mode="d";
 if(mode=="bounded")mode="c"; // the projection variant in the multirun study

 if(mode=="fast"||mode=="fo"||mode=="fd"||mode=="cache"||mode=="late"){
  speed=mode=="cache"?1:mode=="late"?2:3;
  policy=mode=="fo"?3:mode=="fd"?4:2;mode="bounded";
 }
 if(mode=="o")policy=3,mode="bounded";
 if(mode=="d")policy=4,mode="bounded";
 if(mode=="c")policy=2,mode="bounded";
 if(mode=="nox")policy=5,mode="bounded"; // survivor staircase, secondary cap only
 if(mode=="noy")policy=6,mode="bounded"; // survivor staircase, primary cap only
 if(mode=="xonly")policy=7,mode="bounded"; // no survivor staircase
 if(mode=="yonly")policy=8,mode="bounded";
 if(mode=="nofloor")disableFloor=true,mode="bounded";
 if(mode=="defer")speed=2,mode="bounded";
 if(mode=="idorder")changeOrder=true,mode="bounded";
 if(mode=="goal")settleEarly=false,mode="bounded";
 if(mode[0]=='g'&&isdigit(mode[1])){divisor=stoi(mode.substr(1));mode="bounded";}
 if(mode.size()==2&&mode[0]=='r'&&isdigit(mode[1])){shuffleSeed=stoi(mode.substr(1));mode="bounded";}
 if(mode=="a")policy=0,mode="bounded";
 if(mode=="b")policy=1,mode="bounded";
 if(mode=="refresh")refresh=true,mode="bounded";
 if(mode=="bulk")bulk=true,mode="bounded";
 if(mode.size()==4&&mode[0]=='p'){
  pooling=mode[1]=='1';truncateRegion=mode[2]=='1';connectivity=mode[3]=='1';mode="bounded";
 }
 groupProbe=connectivity&&!eager&&(mode=="bounded"||mode=="single"||mode=="broadcast"||mode=="clip");
 connectivity=eager;
 bool pairwise=mode=="l2"||mode=="lo";
 assert(pairwise||mode=="broadcast"||mode=="single"||mode=="clip"||mode=="bounded"||mode=="rebuild"||mode=="ro"||mode=="rp"||mode=="gl"||mode=="glo");
 vector<Trial> jobs;
 unique_ptr<Engine> a;
 ofstream trace;
 if(audit)trace.open("traces/"+name+"_"+tag+".txt");
 cout<<"z,deleted,changed,dirty,groups,retry,sweeps,stops,scans,arcs,reverse,discard,cpu_ns,wall_ns,points,reachable,rss,base,peak,visited,raised,freed,repair_scans,id_hash,probes,complete,excluded,probe_edges,late,unreachable,reverse_ns,prepared,reused_for_retry\n";
 I base=rss();
 for(int z=0;z<int(test.stages.size());z++){
  auto &step=test.stages[z];
  for(auto &[i,c]:step.dif)gold[i]=c;
  meter={};int before=a?a->sweeps:0;I work=a?a->scans:0;
  auto wall=Clock::now();I start=ns();
  f.delta.clear();for(auto [u,v]:step.del)f.remove(u,v);
  vector<int> list;
  if(pairwise){
   if(!z){jobs.reserve(n);for(auto [s,t]:od)jobs.emplace_back(s,t,6);}
   for(int i=0;i<n;i++)if(stepL2(jobs[i],f,!z,mode=="lo"))list.push_back(i);
  }else{
   if(!z){a=make_unique<Engine>(f,od,mode);a->speed=speed;}
   list=a->step(f,!z);
  }
  I elapsed=ns()-start;
  auto duration=chrono::duration_cast<chrono::nanoseconds>(Clock::now()-wall).count();
  auto front=[&](int i)->const Front&{return pairwise?jobs[i].F:a->F[i];};
  sort(list.begin(),list.end());
  uint64_t hit=1;for(int v:list)hit=hit*1099511628211ULL+v;
  I points=0,reach=0;
  for(int i=0;i<n;i++){
   if(!valid(front(i),gold[i],f,od[i].first,od[i].second)){cerr<<"Mismatch "<<name<<" "<<i<<" "<<z<<endl;return 2;}
   points+=gold[i].size();reach+=!gold[i].empty();
  }
  if(audit){
   assert(trace);sort(list.begin(),list.end());
   trace<<"# "<<z<<" "<<list.size()<<"\n";
   for(int i:list){
    trace<<i;
    for(auto &[c,p]:front(i)){
     trace<<" "<<c.first<<":"<<c.second;
     for(int v:p)trace<<","<<v;
    }
    trace<<"\n";
   }
  }
  cout<<z<<','<<step.del.size()<<','<<step.dif.size()<<','<<list.size()<<','<<meter.groups<<','<<meter.retry<<','<<(pairwise?meter.groups:a->sweeps-before)<<','<<meter.restarts<<','<<meter.scans<<','<<meter.edges<<','<<meter.reverse<<','<<meter.discard<<','<<elapsed<<','<<duration<<','<<points<<','<<reach<<','<<rss()<<','<<base<<','<<peak()<<','<<meter.visited<<','<<meter.raised<<','<<meter.freed<<','<<(pairwise?0:a->scans-work)<<','<<hit<<','<<meter.probes<<','<<meter.complete<<','<<meter.excluded<<','<<meter.probeEdges<<','<<meter.late<<','<<meter.unreachable<<','<<meter.reverse_ns<<','<<meter.preparations<<','<<meter.reused_for_retry<<'\n';cout.flush();
 }
}
