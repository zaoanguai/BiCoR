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
   assert(in&&n<=N&&n>0);road(f,tag);assert(f.m==M&&int(f.g.size())==V+1);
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
 map<string,int> ids={{"old",50},{"mp",3},{"l2",6},{"tcs",0}};
 unique_ptr<Engine> a;vector<Trial> jobs;
 int alg=ids.count(mode)?ids.at(mode):-1;
 if(alg<0)assert(mode=="new"||mode=="scan"||mode=="rebuild"||mode=="private"||mode=="rescan"||mode=="bounded"||mode=="broadcast"||mode=="single");
 cout<<"z,edges,changed,touched,cpu_ns,wall_ns,edit_ns,dispatch_repair_ns,rss_kb,peak_kb,base_kb,bounds,entries,stops,sweeps,scans,verified,points\n";
 I base=rss(),points=0;vector<int> all(n);iota(all.begin(),all.end(),0);
 for(int z=0;z<int(test.stages.size());z++){
  auto &step=test.stages[z];
  for(auto &[i,c]:step.dif){points-=gold[i].size();gold[i]=c;points+=c.size();}
  auto wall=Clock::now();I start=ns();
  f.delta.clear();for(auto [u,v]:step.del)f.remove(u,v);
  I after=ns();int count=0;vector<int> list;
  if(alg<0){
   if(!z)a=make_unique<Engine>(f,od,mode);
   list=a->step(f,!z);count=list.size();
  }else{
   if(!z){jobs.reserve(n);for(auto [s,t]:od)jobs.emplace_back(s,t,alg);}
   for(auto &j:jobs){int c=j.calls;j.step(f,!z);count+=j.calls!=c;}
  }
  I end=ns();auto elapsed=chrono::duration_cast<chrono::nanoseconds>(Clock::now()-wall).count();
  // Verify all cost vectors, and validate newly constructed witnesses. Full
  // audits validate even untouched paths on each version outside clocks.
  int checks=0;I bytes=0,entries=0;
  auto front=[&](int i)->const Front&{return alg<0?a->F[i]:jobs[i].F;};
  if(a)for(auto &h:a->H)bytes+=h.bytes(),entries+=h.a.size();
  for(int i=0;i<n;i++)if(costs(front(i))!=gold[i]){
   cerr<<"front mismatch "<<name<<" "<<mode<<" "<<z<<" "<<i<<" "<<od[i].first<<" "<<od[i].second<<endl;return 2;
  }
  for(int i:((audit||!a||!z||z+1==int(test.stages.size()))?all:list)){
   if(!alive(front(i),f,od[i])){cerr<<"bad witness "<<z<<" "<<i<<endl;return 3;}++checks;
  }
  cout<<z<<','<<step.del.size()<<','<<step.dif.size()<<','<<count<<','<<end-start<<','<<elapsed<<','<<after-start<<','<<end-after<<','<<rss()<<','<<peak()<<','<<base<<','<<bytes<<','<<entries<<','<<(a?a->stops:0)<<','<<(a?a->sweeps:0)<<','<<(a?a->scans:0)<<','<<checks<<','<<points<<'\n';
  if(z%25==0)cout.flush();
 }
}
