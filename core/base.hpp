#include "protobase.hpp"
#include <sys/resource.h>
using Key=uint64_t;
Key edgeKey(int u,int v){return (Key(u)<<32)|unsigned(v);}
using Pairs=vector<Arc>;
using Costs=vector<Pair>;
void road(Snapshot& f,string tag){
 load(f,"data/"+tag+"-road-d.txt");
 for(auto &a:f.g)for(auto e:a)assert(e.x>0&&e.y>=0);
}
Costs costs(const Front& F){
 Costs c;for(auto& [x,p]:F)c.push_back(x);return c;
}
bool alive(const Front& F,const Snapshot& f,Arc a){
 for(auto& [c,p]:F)if(!check(p,c,f.g,a.first,a.second))return false;
 return true;
}
// Resample both costs on the same simple arcs. Deletion order and OD are fixed.
void weights(Snapshot&f,string name){
 string kind=name.substr(name.find('-')+1);
 if(kind!="iid"&&kind!="neg")return;
 mt19937 rng(26771+int(f.g.size()));
 for(auto &a:f.r)a.clear();
 for(int u=1;u<int(f.g.size());++u)for(auto &e:f.g[u]){
  int x=11+rng()%30,y=11+rng()%30;
  e.x=x;e.y=kind=="iid"?y:51-x;
  f.r[e.v].push_back({u,x,e.y});
 }
}
