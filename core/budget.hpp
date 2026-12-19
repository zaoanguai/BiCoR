#pragma once
#include "joint.hpp"
namespace ext {
I prepEdges=0,learn=0,prepCalls=0,joins=0,tunes=0,revScans=0;
struct Dists{
 vector<Cost> d;
 vector<int> used;
 Q q;
 explicit Dists(int n):d(n,{INF,INF}){}
 void start(int s,I k=0){
  for(int i:used)d[i]={INF,INF};
  used.clear();for(auto& b:q.bin)b.clear();q.last=q.pending=0;
  used.push_back(s);d[s]={0,0};q.put(k,s);++prepCalls;
 }
 // Process scalar ties to convergence, including zero-cost edges.
 template<bool X,bool guided=false>
 void run(const Graph& g,int target,I cap,const vector<Cost>* h=nullptr){
  auto key=[](Cost c){return X?c.x:c.y;};
  auto f=[&](int v,Cost c){return key(c)+(guided?key((*h)[v]):0);};
  while(q.pending){
   I k=q.next();if(k>cap)break;
   auto& b=q.bin[0];
   while(!b.empty()){
    int u=b.back().v;b.pop_back();--q.pending;Cost a=d[u];
    if(f(u,a)!=k)continue;
    prepEdges+=g[u].size();
    for(auto e:g[u]){
     auto &p=d[e.v];Cost z{a.x+e.x,a.y+e.y};
     if(X?z<p:tie(z.y,z.x)<tie(p.y,p.x)){
      I j=f(e.v,z);if(guided && j>cap)continue;
      if(p.x==INF)used.push_back(e.v);
      if(key(z)!=key(p)||j==k)q.put(j,e.v);
      p=z;
     }
    }
   }
   if(target>=0&&key(d[target])<=k)break;
  }
 }
};
void linkPath(Path& p,const vector<Cost>& d,const Graph& g,int t){
 while(p.back()!=t){
  int u=p.back();auto z=d[u];
  auto it=find_if(g[u].begin(),g[u].end(),[&](Edge e){return d[e.v].x+e.x==z.x&&d[e.v].y+e.y==z.y;});
  assert(it!=g[u].end());p.push_back(it->v);
 }
}
struct Node{
 I f1,f2,g1,g2;int v,par;
 bool operator<(const Node& n)const{return tie(f1,f2,v)>tie(n.f1,n.f2,n.v);}
};
struct Side{
 vector<I> best,tuned;vector<int> visited;
 vector<pair<int,int>> pred;priority_queue<Node> open;
 explicit Side(int n):best(n,INF),tuned(n,0){}
 void reset(){
  for(int v:visited){best[v]=INF;tuned[v]=0;}
  visited.clear();pred.clear();open={};
 }
 Path path(int v,int par){
  Path p{v};while(par>=0){auto z=pred[par];p.push_back(z.first);par=z.second;}
  reverse(p.begin(),p.end());return p;
 }
};
struct Boba {
 Dists fx,fy,rx,ry;Side a,b;
 Boba(int n,bool group):fx(n),fy(n),rx(group?0:n),ry(group?0:n),a(n),b(n){}
 Front solve(const Snapshot& f,int s,int t,const Front& old,bool outer,Scratch* group){
  const auto &X=group?group->x:rx.d,&Y=group?group->y:ry.d;
  if(!group){
   fx.start(s);fx.run<true>(f.g,t,INF);
   if(fx.d[t].x==INF)return {};
   ry.start(t);ry.run<false>(f.r,s,INF);
   auto L=fx.d[t],R=ry.d[s];
   if(L.x!=R.x){
    fx.run<true>(f.g,-1,R.x);ry.run<false>(f.r,-1,L.y);
    rx.start(t,L.x);rx.run<true,true>(f.r,-1,R.x,&fx.d);
   }else{
    Path p{t};linkPath(p,fx.d,f.r,s);reverse(p.begin(),p.end());return {{{L.x,L.y},move(p)}};
   }
  }else if(X[s].x==INF)return {};
  Front out;Mask mask;
  auto L=X[s],R=Y[s];
  auto add=[&](const vector<Cost>& h){Path p{s};linkPath(p,h,f.g,t);out.emplace(Pair{h[s].x,h[s].y},move(p));};
  add(X);if(L.x==R.x)return out;
  add(Y);
  if(outer)mask=Mask(f,s,t,old,false);
  I U=min(R.x,mask.rx),V=min(L.y,mask.by);
  if(L.x<U&&R.y<V){
   if(group){fx.start(s,L.x);fx.run<true,true>(f.g,-1,R.x,&X);}
   fy.start(s,R.y);fy.run<false,true>(f.g,-1,L.y,&Y);
   a.reset();b.reset();
   a.open.push({L.x,R.y,0,0,s,-1});b.open.push({R.y,L.x,0,0,t,-1});
   // Interleave enhanced BOA* steps on one pinned CPU. Keys use local
   // objective order. First expansions tune only the opposite secondary key.
   auto step=[&](auto forward,Side& q,Side& other,I& u,I& v){
    constexpr bool F=decltype(forward)::value;
    auto& G=F?f.g:f.r;auto& P=F?X:fy.d;auto& S=F?Y:fx.d;
    auto first=[](Cost c){return F?c.x:c.y;};auto second=[](Cost c){return F?c.y:c.x;};
    while(!q.open.empty()){
     Node l=q.open.top();q.open.pop();int i=l.v;
     if(l.f1>=u){q.open={};return;}
     if(l.g2>=q.best[i]||l.f2>=v)continue;
     if(q.best[i]==INF){q.visited.push_back(i);q.tuned[i]=l.g1;tunes+=l.g1>first(F?fx.d[i]:Y[i]);}
     q.best[i]=l.g2;
     I complete=l.g2+second(P[i]);
     if(complete<v){
      v=complete;Path p=q.path(i,l.par);linkPath(p,P,G,F?t:s);
      if(!F)reverse(p.begin(),p.end());
      out.emplace(F?Pair{l.f1,v}:Pair{v,l.f1},move(p));++joins;
     }
     if(first(P[i])==first(S[i])||l.f2>=v)return;
     int mark=q.pred.size();q.pred.emplace_back(i,l.par);
     ++meter.scans;revScans+=!F;meter.edges+=G[i].size();
     for(auto e:G[i]){
      I g1=l.g1+(F?e.x:e.y),g2=l.g2+(F?e.y:e.x);
      if(g2>=q.best[e.v])continue;
      I f1=g1+first(P[e.v]),f2=g2+max(second(S[e.v]),other.tuned[e.v]);
      if(f1<u&&f2<v)q.open.push({f1,f2,g1,g2,e.v,mark});
     }
     return;
    }
   };
   while(!a.open.empty()||!b.open.empty()){
    step(true_type{},a,b,U,V);step(false_type{},b,a,V,U);
   }
  }
  return mask.merge(move(out));
 }
};
struct Adaptive{
 struct Cell{Cost h,g;int tag=0,par=-1;};
 vector<Cell> c; int tag=0;vector<int> closed;
 vector<unordered_map<int,Cost>> learned;
 Side q;
 Adaptive(int n,int groups):c(n),learned(groups),q(n){}
 Front solve(const Snapshot& f,int s,int t,const Front& old,bool outer,const Bound& base,int gr,I& remaining,bool& cut,bool interior){
  cut=false;
  auto charge=[&](I n){ if(remaining<n){cut=true;remaining=0;return false;}remaining-=n;return true; };
  Mask mask;if(outer)mask=Mask(f,s,t,old,false);
  auto& table=learned[gr];++tag;
  auto at=[&](int i)->Cell&{
   Cell& r=c[i];
   if(r.tag!=tag){
    r.tag=tag;r.g={INF,INF};
    auto it=table.find(i);r.h=it==table.end()?base.get(i):it->second;
   }
   return r;
  };
  Front out;
  // Lexicographic A* using (h_i,0) and cost ties on the other g.
  // Only scalar settled g_i enters Adaptive A*'s CLOSED update.
  auto scalar=[&](auto primary){
   constexpr bool X=decltype(primary)::value;
   auto x=[](Cost a){return X?a.x:a.y;};auto y=[](Cost a){return X?a.y:a.x;};
   priority_queue<Node> open;closed.clear();++prepCalls;
   at(s).g={0,0};at(s).par=-1;
   open.push({x(at(s).h),0,0,0,s,-1});
   while(!open.empty()){
    auto a=open.top();open.pop();auto u=a.v;auto g=c[u].g;
    if(a.g1!=x(g)||a.g2!=y(g))continue;
    if(u==t){
     Path p;for(int i=t;i!=-1;i=c[i].par)p.push_back(i);
     reverse(p.begin(),p.end());out.emplace(Pair{g.x,g.y},move(p));
     for(int i:closed){
      auto &r=c[i];I improved=x(g)-x(r.g);assert(improved>=x(r.h));
      if(improved>x(r.h)){
       if(X)r.h.x=improved;else r.h.y=improved;
       table[i]=r.h;++learn;
      }
      r.g={INF,INF};
     }
     c[t].g={INF,INF};return g;
    }
    if(!charge(f.g[u].size()))return Cost{INF,INF};
    closed.push_back(u);prepEdges+=f.g[u].size();
    for(auto e:f.g[u]){
     auto &r=at(e.v);auto &v=r.g;Cost z{g.x+e.x,g.y+e.y};
     if(X?z<v:tie(z.y,z.x)<tie(v.y,v.x)){
      v=z;r.par=u;open.push({x(z)+x(r.h),y(z),x(z),y(z),e.v,-1});
     }
    }
   }
   return Cost{INF,INF};
  };
  auto L=scalar(true_type{});if(L.x==INF)return {};
  // Clear unsettled costs as well. Persistent changes are already in table.
  ++tag;
  auto R=scalar(false_type{});if(cut)return {};assert(R.y<INF);
  I U=min(mask.rx,R.x),V=min(mask.by,L.y);
  if(L.x<U&&R.y<V){
   auto accepted=[&](I x,I y){
    if(!interior)return true;
    auto it=mask.kept.upper_bound(Pair{x,INF});
    return it==mask.kept.begin()||y<prev(it)->first.second;
   };
   q.reset();q.open.push({L.x,R.y,0,0,s,-1});
   while(!q.open.empty()){
    auto a=q.open.top();q.open.pop();int i=a.v;
    if(a.f1>=U)break;
    if(a.f2>=V||a.g2>=q.best[i]||!accepted(a.f1,a.f2))continue;
    if(q.best[i]==INF)q.visited.push_back(i);
    q.best[i]=a.g2;
    if(i==t){V=a.g2;out.emplace(Pair{a.g1,a.g2},q.path(t,a.par));continue;}
    if(!charge(f.g[i].size()))return {};
    int par=q.pred.size();q.pred.emplace_back(i,a.par);++meter.scans;meter.edges+=f.g[i].size();
    for(auto e:f.g[i]){
     I x=a.g1+e.x,y=a.g2+e.y;
     if(y>=q.best[e.v])continue;
     auto h=at(e.v).h;
     if(x+h.x<U&&y+h.y<V&&accepted(x+h.x,y+h.y))q.open.push({x+h.x,y+h.y,x,y,e.v,par});
    }
   }
  }
  return mask.merge(move(out));
 }
};

struct Suite: Engine{
 string variant;
 unique_ptr<Adaptive> adapt;
 Suite(const Snapshot& f,const Pairs& od,string m):Engine(f,od,m=="re"?"rebuild":"bounded"),variant(m){
  if(m!="re")adapt=make_unique<Adaptive>(f.g.size(),H.size());
 }
 vector<int> process(const Snapshot& f,bool init){
  if(init||variant=="re")return Engine::step(f,init);
  ++epoch;vector<int> dirty;
  for(auto [u,v]:f.delta){
   auto it=inv.ix.find(edgeKey(u,v));if(it==inv.ix.end())continue;
   for(int i:it->second)if(marked[i]!=epoch)dirty.push_back(i),marked[i]=epoch;
  }
  map<int,vector<int>> todo;
  for(int i:dirty)todo[group[i]].push_back(i);
  for(auto& [g,ids]:todo){
   ++meter.groups;int t=od[ids.front()].second;sort(ids.begin(),ids.end());
   vector<int> retry,srcs;
   bool gate=any_of(f.delta.begin(),f.delta.end(),[&](Arc e){return e.second==t;});
   I left=min(H[g].volume,f.m/(gate?2:4));
   for(int i:ids){
    int s=od[i].first;
    if(f.g[s].empty()||f.r[t].empty()){F[i].clear();continue;}
    bool live=false;for(auto& [cost,p]:F[i])if(check(p,cost,f.g,s,t)){live=true;break;}
    if(!live){++meter.late;if(!reachable(f,s,t)){F[i].clear();++meter.unreachable;continue;}}
    if(left>0){
     bool cut=false;auto result=adapt->solve(f,s,t,F[i],variant!="ab",H[g],g,left,cut,variant=="abd");
     if(!cut){F[i]=move(result);continue;}
     ++meter.restarts;
    }
    retry.push_back(i);srcs.push_back(s);
   }
   if(!retry.empty()){
    meter.retry+=retry.size();scratch.setup(f.r,t,srcs,nullptr);++sweeps;
    for(int i:retry)F[i]=scratch.fresh(f,od[i].first,t);
   }
   for(int i:ids)inv.replace(i,F[i]);
  }
  return dirty;
 }
};
}
