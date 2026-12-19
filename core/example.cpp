#include "joint.hpp"
int main(){
 Snapshot f; f.g.resize(9);f.r.resize(9);string names=" suvwxzrt";
 auto edge=[&](char a,char b,int x,int y){int i=names.find(a),j=names.find(b);f.g[i].push_back({j,x,y});f.r[j].push_back({i,x,y});++f.m;};
 edge('s','x',1,8);edge('x','t',2,2);edge('x','w',2,0);
 edge('s','u',1,1);edge('u','w',1,3);edge('s','v',1,2);edge('v','w',1,1);
 edge('w','t',2,5);edge('w','z',2,1);edge('z','t',2,0);edge('s','r',2,2);edge('r','t',3,5);edge('s','t',5,6);
 Pairs od={{1,8},{2,8}};groupProbe=true;connectivity=false;policy=4;
 Engine a(f,od,"bounded");a.step(f,true); auto &h=a.H[0];
 auto show=[&](const Front& front){for(auto& [c,p]:front){cout<<c.first<<","<<c.second<<" ";for(int v:p)cout<<names[v];cout<<"  ";}cout<<endl;};
 show(a.F[0]);f.remove(1,8);
 cout<<"m="<<f.m<<" Dt="<<h.volume<<" limit="<<min(h.volume,f.m/2)<<endl;
 for(int rule:{1,3,4,2}){
 policy=rule;vector<Triple> seq;recorder=&seq;
 auto r=a.repair(f,1,8,h,a.F[0],INF);recorder=nullptr;
 cout<<"policy "<<rule<<" full scans="<<r.exp<<" edges="<<r.arcs<<" at ";for(auto [v,x,y]:seq)cout<<names[v];cout<<endl;show(r.paths);
 }
 policy=4;meter={};auto prev=a.sweeps;auto hits=a.step(f,false);
 cout<<"hits="<<hits.size()<<" discarded edges="<<meter.discard<<" restarts="<<meter.restarts<<" fallback queries="<<meter.retry<<" fresh="<<a.sweeps-prev<<endl;show(a.F[0]);
}
