#include "extra.hpp"
using namespace ext;
int main(){
 mt19937 rnd(306301);
 long long checks=0,pts=0,dis=0,nontriv=0;
 for(int it=0;it<1500;it++){
  int n=3+rnd()%7;
  Snapshot f;f.g.resize(n+1);f.r.resize(n+1);f.m=0;
  Pairs od,es;
  for(int i=1;i<=n;i++)for(int j=1;j<=n;j++)if(i!=j){
   od.emplace_back(i,j);
   if(rnd()%100<35){
    int x=1+rnd()%7,y=rnd()%8;
    f.g[i].push_back({j,x,y});f.r[j].push_back({i,x,y});++f.m;
    es.emplace_back(i,j);
   }
  }
  shuffle(es.begin(),es.end(),rnd);
  vector<unique_ptr<Suite>> sol;
  for(string m:{"tbda","plus","enh"})sol.push_back(make_unique<Suite>(f,od,m));
  for(int z=0;z<=4;z++){
   f.delta.clear();
   if(z)for(int i=0;i<2&&!es.empty();i++){
    auto [s,t]=es.back();es.pop_back();f.remove(s,t);
   }
   for(auto &a:sol)a->process(f,!z);
   for(int j=0;j<int(od.size());j++){
    auto [s,t]=od[j];Costs c;
    auto dfs=[&](auto &&self,int i,int seen,I x,I y)->void{
     if(i==t){c.emplace_back(x,y);return;}
     for(auto e:f.g[i])if(!(seen>>e.v&1))self(self,e.v,seen|(1<<e.v),x+e.x,y+e.y);
    };
    dfs(dfs,s,1<<s,0,0);
    sort(c.begin(),c.end());Costs gold;
    for(auto p:c)if(gold.empty()||p.second<gold.back().second)gold.push_back(p);
    ++checks;pts+=gold.size();dis+=gold.empty();nontriv+=gold.size()>1;
    for(auto &a:sol)if(!valid(a->F[j],gold,f,s,t)){cerr<<it<<" "<<z<<" "<<s<<" "<<t<<" "<<a->more->m<<"\n";return 2;}
   }
  }
 }
 cout<<"PASS graphs=1500 versions=5 OD-versions="<<checks<<" points="<<pts<<" unreachable="<<dis<<" multi-point="<<nontriv<<" solver-checks="<<checks*3<<endl;
}
