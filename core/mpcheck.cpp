#include "joint.hpp"
// Exhaustive simple paths, independent of both shortest-path kernels.
Costs brute(const Graph&g,int s,int t){
 vector<bool> used(g.size());set<Pair> out;
 function<void(int,I,I)> go=[&](int u,I x,I y){
  if(u==t){out.emplace(x,y);return;}
  used[u]=true;
  for(auto e:g[u])if(!used[e.v])go(e.v,x+e.x,y+e.y);
  used[u]=false;
 };
 go(s,0,0);Costs c;I best=INF;
 for(auto p:out)if(p.second<best)best=p.second,c.push_back(p);
 return c;
}
int main(){
 mt19937 gen(192173);I tests=0,runs=0,empty=0,alternates=0,stops=0,changed=0;
 for(int iter=0;iter<1000;iter++){
  int n=3+gen()%7;Snapshot f;f.g.resize(n+1);f.r.resize(n+1);Pairs del,od;
  for(int i=1;i<=n;i++)for(int j=1;j<=n;j++)if(i!=j){
   od.emplace_back(i,j);
   if(gen()%100<40){
    int x=1+gen()%4,y=iter%7?gen()%5:0;
    f.g[i].push_back({j,x,y});f.r[j].push_back({i,x,y});++f.m;del.emplace_back(i,j);
   }
  }
  shuffle(del.begin(),del.end(),gen);vector<unique_ptr<Engine>> engines;
  for(string name:{"bounded","bounded","bounded","clip"})engines.emplace_back(new Engine(f,od,name));
  vector<Trial> mp;for(auto [s,t]:od)mp.emplace_back(s,t,3);
  static I dormant=0,wakes=0,muted=0;
  vector<int> flags(od.size());
  vector<Costs> prev(od.size());Oracle ref(n+1);
  for(int z=0;;z++){
   f.delta.clear();
   if(z)for(int j=1+gen()%5;j>0&&!del.empty();j--){auto [u,v]=del.back();del.pop_back();f.remove(u,v);}
   vector<Costs> gold;
   for(auto [s,t]:od){auto c=brute(f.g,s,t);assert(ref.solve(f,s,t)==c);gold.push_back(c);empty+=c.empty();}
   vector<int> hit;
   for(int i=0;i<int(od.size());i++){
    auto [s,t]=od[i];auto& job=mp[i];
    bool internal=false;
    if(z&&alive(job.F,f,od[i])&&!job.F.empty()){
     for(auto [u,v]:f.delta)for(auto idx:job.pa->labels[u]){
      int root=job.pa->tree[idx].parent;
      if(root>=0&&job.pa->tree[root].u==v)internal=true;
     }
    }
    int prevCalls=job.calls;job.step(f,!z);assert(valid(job.F,gold[i],f,s,t));
    if(job.calls!=prevCalls&&flags[i])++wakes,flags[i]=0;
    if(internal){assert(job.calls==prevCalls);++dormant;flags[i]=1;}
    if(job.calls==prevCalls&&!job.waiting.empty())++muted;
   }
   int id=0;
   for(auto& ptr:engines){
    policy=min(2,id++);
    auto& a=*ptr;auto dirty=a.step(f,!z);sort(dirty.begin(),dirty.end());
    if(id==3)hit=dirty;
    if(a.mode=="scan")assert(dirty==hit);
    for(int i=0;i<int(od.size());i++){
     auto [s,t]=od[i];assert(valid(a.F[i],gold[i],f,s,t));++tests;
     if(!a.rebuild){
      auto &h=a.H[a.group[i]];auto b=h.get(t);assert(!b.x&&!b.y);
      for(int u=1;u<=n;u++)for(auto e:f.g[u]){
       auto p=h.get(u),q=h.get(e.v);assert(p.x<=e.x+q.x&&p.y<=e.y+q.y);
      }
     }
    }
   }
   if(z)for(int i:hit){if(gold[i]==prev[i])alternates++;else changed++;}
   runs+=od.size();prev=move(gold);if(del.empty())break;
  }
  stops+=engines[2]->stops;
  if(iter==999)cout<<"MP+ internal-only="<<dormant<<" later_wake="<<wakes<<" pending_pair_versions="<<muted<<endl;
 }
 cout<<"graphs=1000 cases="<<runs<<" comparisons="<<tests<<" no_path="<<empty<<" same_cost_replacements="<<alternates<<" changed="<<changed<<" restarts="<<stops<<endl;
 assert(alternates&&stops&&changed&&empty);
}
