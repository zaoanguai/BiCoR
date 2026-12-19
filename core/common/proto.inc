// Replanning after edge deletions. All graph input is loaded before timing.
// Every entry in an old path is a vertex ID (simple directed graph).
#define main legacy
#include "search.cpp"
#undef main
#include "prep.inc"
using Path=vector<int>;
using Pair=pair<I,I>;
using Front=map<Pair,Path>;
struct Label{I k,c;int v,parent;};
struct Pending {
 I last=0,count=0;
 vector<Label> b[65];
 int id(I k)const{return k==last?0:64-__builtin_clzll(last^k);}
 void add(Label x){b[id(x.k)].push_back(x);count++;}
 template<class Keep> vector<Label>& next(int flags,Keep keep){
  if(!b[0].size()){
   int i=1;while(!b[i].size())++i;
   last=min_element(b[i].begin(),b[i].end(),[](Label a,Label d){return a.k<d.k;})->k;
   if(flags&1){
    for(auto x:b[i]){
     if(keep(x))b[id(x.k)].push_back(x);
     else --count;
    }
   }else for(auto x:b[i])b[id(x.k)].push_back(x);
   if((flags&2)&&b[i].capacity()>=256)vector<Label>().swap(b[i]);
   else b[i].clear();
  }
  count-=b[0].size();return b[0];
 }
};
struct Gap{
 vector<Pair> corners;
 I cap(I x)const{
  auto it=upper_bound(corners.begin(),corners.end(),Pair{x,INF});
  return it==corners.end()?-1:it->second;
 }
};
struct Step{int v,parent;};
struct Out{Front paths; I exp=0,arcs=0;double rev=0;int restarted=0;};
Graph readG(string file,Graph&r){
 ifstream f(file);int n,m;f>>n>>m;assert(f);
 Graph g(n+1);r.resize(n+1);
 for(int i=0;i<m;i++){
  int u,v,x,y;f>>u>>v>>x>>y;assert(f&&x>0&&y>=0);
  g[u].push_back({v,x,y});r[v].push_back({u,x,y});
 }
 return g;
}
bool check(const Path&p,Pair cost,const Graph&g,int s,int t){
 assert(!p.empty()&&p.front()==s&&p.back()==t);I a=0,c=0;
 for(int i=1;i<int(p.size());++i){
  int u=p[i-1],v=p[i];
  auto z=find_if(g[u].begin(),g[u].end(),[&](Edge e){return e.v==v;});
  if(z==g[u].end())return false;
  a+=z->x;c+=z->y;
 }
 assert(cost==make_pair(a,c));return true;
}
enum Mode{FULL,SEED,GAP,STALE,GUARD};
Out solve2(const Graph&g,const Graph&r,int s,int t,const vector<Cost>&d,const vector<Cost>&l,const Front&old,Mode mode,I budget,bool initial=false,bool suspend=false,int flags=0,I renew=0,I ceiling=INF){
 Out out;Gap windows;
 if(mode==FULL||mode==STALE)windows.corners.emplace_back(INF,INF);
 else{
  bool failed=false;I top=INF;
  for(auto& row:old){
   auto [x,y]=row.first;
   if(!check(row.second,row.first,g,s,t)){failed=true;continue;}
   if(failed||mode==SEED)windows.corners.emplace_back(x,top);
   top=y;failed=false;
   out.paths.insert(row);
  }
  if(failed||mode==SEED)windows.corners.emplace_back(INF,top);
 }
 vector<Cost>a,b;
 if(mode==FULL&&!initial){
  double t0=ms();
  tie(a,b)=prep(r,s,t,true);out.rev=ms()-t0;
  if(a[s].x==INF)return out;
 }
 auto& X=mode==FULL&&!initial?a:d;auto& Y=mode==FULL&&!initial?b:l;
 if(X[s].x==INF||windows.corners.empty())return out;
 I cap=INF,R=mode==FULL?Y[s].x:INF;
 vector<I> best(g.size(),INF);
 vector<int> link(g.size(),-1);
 vector<unsigned char> active(g.size(),0);
 vector<Step> trace;
 auto save=[&](Label v,I y,bool end=false){
  Path p{v.v};int i=v.parent;
  while(i>=0){p.push_back(trace[i].v);i=trace[i].parent;}
  reverse(p.begin(),p.end());
  auto& h=end?Y:X;
  while(p.back()!=t){
   int u=p.back();bool ok=false;
   for(auto e:g[u])if(h[e.v].x+e.x==h[u].x&&h[e.v].y+e.y==h[u].y){p.push_back(e.v);ok=true;break;}
   assert(ok);
  }
  out.paths.emplace(Pair{v.k,y},move(p));
 };
 if(mode==FULL)save({R,0,s,-1},Y[s].y,true);
 Pending q;
 if(X[s].x<R)q.add({X[s].x,0,s,-1});
 vector<int> heap;
 auto cmp=[&](int i,int j){return X[i].x<X[j].x;};
 while(q.count){
  auto& bin=q.next(flags,[&](const Label& z){
   return z.c<best[z.v]&&z.c+Y[z.v].y<cap;
  });I k=q.last;cap=min(cap,windows.cap(k));
  if(cap<=0)break;
  if(mode==FULL){
   I h=cap;Label winner{};
   for(auto z:bin)if(z.c+X[z.v].y<h){h=z.c+X[z.v].y;winner=z;}
   if(h<cap){cap=h;save(winner,h);}
  }
  auto offer=[&](int v,I c,int p){
   if(c>=best[v]||c+Y[v].y>=cap)return;
   best[v]=c;link[v]=p;
   if(!active[v]){active[v]=1;heap.push_back(v);push_heap(heap.begin(),heap.end(),cmp);}
  };
  for(auto z:bin)offer(z.v,z.c,z.parent);
  bin.clear();
  while(!heap.empty()){
   pop_heap(heap.begin(),heap.end(),cmp);int v=heap.back();heap.pop_back();active[v]=0;
   I c=best[v];
   if(v==t){
    assert(mode!=FULL);save({k,c,v,link[v]},c);cap=c;if(renew)budget=min(ceiling,out.arcs+renew);continue;
   }
   if((mode==GUARD||mode==SEED)&&out.arcs+I(g[v].size())>budget){
    if(suspend){out.restarted=1;return out;}
    auto z=solve2(g,r,s,t,d,l,old,FULL,budget);
    z.arcs+=out.arcs;z.exp+=out.exp;z.restarted=1;
    return z;
   }
   int idx=trace.size();trace.push_back({v,link[v]});out.exp++;out.arcs+=g[v].size();
   for(auto e:g[v]){
    int w=e.v;I z=c+e.y;
    if(z>=best[w]||z+Y[w].y>=cap||X[w].x==INF)continue;
    I j=k-X[v].x+e.x+X[w].x;assert(j>=k);
    if(j>=R)continue;
    if(j==k)offer(w,z,idx);else q.add({j,z,w,idx});
   }
  }
 }
 return out;
}
Out patchRepair(I floorY,const Graph&g,const Graph&r,int s,int t,const vector<Cost>&d,const vector<Cost>&l,const Front&old,Mode mode,I budget,bool initial=false,bool suspend=false,int flags=0,I renew=0,I ceiling=INF){
 Out out;Gap windows;
 if(mode==FULL||mode==STALE)windows.corners.emplace_back(INF,INF);
 else{
  bool failed=false;I top=INF;
  for(auto& row:old){
   auto [x,y]=row.first;
   if(!check(row.second,row.first,g,s,t)){failed=true;continue;}
   if(failed||mode==SEED)windows.corners.emplace_back(x,top);
   top=y;failed=false;
   out.paths.insert(row);
  }
  if(failed||mode==SEED)windows.corners.emplace_back(INF,top);
 }
 vector<Cost>a,b;
 if(mode==FULL&&!initial){
  double t0=ms();
  tie(a,b)=prep(r,s,t,true);out.rev=ms()-t0;
  if(a[s].x==INF)return out;
 }
 auto& X=mode==FULL&&!initial?a:d;auto& Y=mode==FULL&&!initial?b:l;
 if(X[s].x==INF||windows.corners.empty())return out;
 I cap=INF,R=mode==FULL?Y[s].x:INF;
 struct Cell{I value=INF;int pred=-1;bool open=false;};
 struct Page{Cell cells[128];};
 vector<unique_ptr<Page>> pages((g.size()+127)/128);
 auto access=[&](int v)->Cell&{
  auto &p=pages[v>>7];if(!p)p=make_unique<Page>();return p->cells[v&127];
 };
 auto lb=[&](int v){return v==t?Y[v].y:max(floorY,Y[v].y);};
 vector<Step> trace;
 auto save=[&](Label v,I y,bool end=false){
  Path p{v.v};int i=v.parent;
  while(i>=0){p.push_back(trace[i].v);i=trace[i].parent;}
  reverse(p.begin(),p.end());
  auto& h=end?Y:X;
  while(p.back()!=t){
   int u=p.back();bool ok=false;
   for(auto e:g[u])if(h[e.v].x+e.x==h[u].x&&h[e.v].y+e.y==h[u].y){p.push_back(e.v);ok=true;break;}
   assert(ok);
  }
  out.paths.emplace(Pair{v.k,y},move(p));
 };
 if(mode==FULL)save({R,0,s,-1},Y[s].y,true);
 Pending q;
 if(X[s].x<R)q.add({X[s].x,0,s,-1});
 vector<int> heap;
 auto cmp=[&](int i,int j){return X[i].x<X[j].x;};
 while(q.count){
  auto& bin=q.next(flags,[&](const Label& z){
   return z.c<access(z.v).value&&z.c+lb(z.v)<cap;
  });I k=q.last;cap=min(cap,windows.cap(k));
  if(cap<=0)break;
  if(mode==FULL){
   I h=cap;Label winner{};
   for(auto z:bin)if(z.c+X[z.v].y<h){h=z.c+X[z.v].y;winner=z;}
   if(h<cap){cap=h;save(winner,h);}
  }
  auto offer=[&](int v,I c,int p){
   if(c>=access(v).value||c+lb(v)>=cap)return;
   access(v).value=c;access(v).pred=p;
   if(!access(v).open){access(v).open=1;heap.push_back(v);push_heap(heap.begin(),heap.end(),cmp);}
  };
  for(auto z:bin)offer(z.v,z.c,z.parent);
  bin.clear();
  while(!heap.empty()){
   pop_heap(heap.begin(),heap.end(),cmp);int v=heap.back();heap.pop_back();access(v).open=0;
   I c=access(v).value;
   if(v==t){
    assert(mode!=FULL);save({k,c,v,access(v).pred},c);cap=c;if(renew)budget=min(ceiling,out.arcs+renew);continue;
   }
   if((mode==GUARD||mode==SEED)&&out.arcs+I(g[v].size())>budget){
    if(suspend){out.restarted=1;return out;}
    auto z=solve2(g,r,s,t,d,l,old,FULL,budget);
    z.arcs+=out.arcs;z.exp+=out.exp;z.restarted=1;
    return z;
   }
   int idx=trace.size();trace.push_back({v,access(v).pred});out.exp++;out.arcs+=g[v].size();
   for(auto e:g[v]){
    int w=e.v;I z=c+e.y;
    if(z>=access(w).value||z+lb(w)>=cap||X[w].x==INF)continue;
    I j=k-X[v].x+e.x+X[w].x;assert(j>=k);
    if(j>=R)continue;
    if(j==k)offer(w,z,idx);else q.add({j,z,w,idx});
   }
  }
 }
 return out;
}
using Arc=pair<int,int>;
struct Snapshot {
 Graph g,r;vector<Arc> delta;I m=0;
 void remove(int u,int v){
  auto drop=[](vector<Edge>&z,int v){
   auto i=find_if(z.begin(),z.end(),[&](Edge e){return e.v==v;});assert(i!=z.end());z.erase(i);
  };
  drop(g[u],v);drop(r[v],u);m--;delta.push_back({u,v});
 }
};
struct Query{int id,s,t;vector<int>hit;vector<vector<Pair>>truth;};
struct TCS{
 vector<Cost>d,l;
 Front initial(const Snapshot&f,int s,int t){
  tie(d,l)=prep(f.r,s,t,true);
  if(d[s].x==INF)return {};
  auto z=solve2(f.g,f.r,s,t,d,l,{},FULL,f.m/4,true);
  I R=l[s].x,B=d[s].y;
  for(auto&c:d)c.x=min(R,c.x);
  for(auto&c:l)c.y=min(B,c.y);
  return move(z.paths);
 }
};
long long ns(){
 timespec x;clock_gettime(CLOCK_PROCESS_CPUTIME_ID,&x);return x.tv_sec*1000000000LL+x.tv_nsec;
}

struct Counts{I exp=0,arcs=0;int call=0,restart=0,trigger=0,nx=0,ny=0,retry=0;};
template<bool X> int local(TCS& tc,const Graph& r,int t,int limit){
 // At the first unprocessed minimum k, min(distance,k) is exact everywhere.
 vector<I> a(r.size(),INF);
 using K=pair<I,int>;
 priority_queue<K,vector<K>,greater<K>> q;
 a[t]=0;q.emplace(0,t);int n=0;I k=INF;
 while(!q.empty()){
  auto [d,v]=q.top();q.pop();if(d!=a[v])continue;
  if(n>=limit){k=d;break;}
  n++;
  for(auto e:r[v]){
   I w=X?e.x:e.y;
   if(d+w<a[e.v]){a[e.v]=d+w;q.emplace(d+w,e.v);}
  }
 }
 for(int v=1;v<int(r.size());v++){
  I& b=X?tc.d[v].x:tc.l[v].y;
  b=max(b,min(k,a[v]));
 }
 return n;
}

#ifdef TRACK
// Separate, untimed build. Count requested bytes, not malloc size classes or RSS.
static long long liveBytes=0,peakBytes=0;
struct alignas(max_align_t) Header{size_t n;};
void* operator new(size_t n){
 auto p=static_cast<Header*>(malloc(sizeof(Header)+n));if(!p)throw bad_alloc();
 p->n=n;liveBytes+=n;peakBytes=max(peakBytes,liveBytes);return p+1;
}
void operator delete(void* p)noexcept{
 if(!p)return;auto a=static_cast<Header*>(p)-1;liveBytes-=a->n;free(a);
}
void operator delete(void* p,size_t)noexcept{::operator delete(p);}
void* operator new[](size_t n){return ::operator new(n);}
void operator delete[](void*p)noexcept{::operator delete(p);}
void operator delete[](void*p,size_t)noexcept{::operator delete(p);}
#else
static long long liveBytes=0,peakBytes=0;
#endif
enum Rule{NEST,H,ONE,TWO,UNLIMITED,UNIFORM,ADAPTIVE,FLOORQ,FLOOR2,FILTER,TRIM,BOTH,HLEAN,ALEAN,FREEQ,COUNT};
struct Stat{I call=0,gate=0,stop=0,retry=0,arcs=0,exp=0,part=0;};
Stat advancePolicy(int mode,Front& F,TCS& tc,const Snapshot& f,int s,int t){
 Stat a;
 if(s!=t&&(f.g[s].empty()||f.r[t].empty())){F.clear();return a;}
 bool dirty=false;for(auto&[c,p]:F)if(!check(p,c,f.g,s,t)){dirty=true;break;}
 if(!dirty)return a;
 a.call=1;
 I beta=INF;for(auto e:f.r[t])beta=min(beta,I(e.y));
 if(mode!=50&&beta>0)for(int v=1;v<int(tc.l.size());v++)if(v!=t)tc.l[v].y=max(tc.l[v].y,beta);
 a.gate=any_of(f.delta.begin(),f.delta.end(),[&](Arc e){return e.second==t;});
 if(a.gate && mode!=49){local<false>(tc,f.r,t,4);local<true>(tc,f.r,t,32);}
 bool adaptive=false;
 I b=f.m/(a.gate?2:4);
 switch(mode){
 case 40:b=f.m/8;break;
 case 41:b=f.m/4;break;
 case 42:b=f.m/2;break;
 case 43:b=f.m;break;
 case 44:b=2*f.m;break;
 case 45:b=INF;break;
 case 50:case 15:case 46:case 47:case 48:case 49:break;
 default:abort();
 }
 auto attempt=[&](){if(mode==50)return patchRepair(beta,f.g,f.r,s,t,tc.d,tc.l,F,GUARD,b,false,true,3);return solve2(f.g,f.r,s,t,tc.d,tc.l,F,mode==47?SEED:GUARD,b,false,mode!=15,(mode==48||mode==15)?0:3);};
 auto z=attempt();a.arcs=z.arcs;
 if(z.restarted&&adaptive&&a.gate){
  z=Out{};a.retry=1;local<true>(tc,f.r,t,750);
  z=attempt();a.arcs+=z.arcs;
 }
 a.stop=z.restarted;a.exp=z.exp;a.part=z.arcs;
 if(a.stop&&mode!=15&&mode!=NEST){
  z=Out{};
  z=solve2(f.g,f.r,s,t,tc.d,tc.l,F,FULL,INF);a.arcs+=z.arcs;a.exp+=z.exp;
 }
 F=move(z.paths);return a;
}

using Arc=pair<int,int>;
Pair extend(Pair c,Edge e){return {c.first+e.x,c.second+e.y};}
Pair plusC(Pair a,Pair b){return {a.first+b.first,a.second+b.second};}
bool leq(Pair a,Pair b){return a.first<=b.first&&a.second<=b.second;}
vector<Pair> heuristic(const Graph&g,int s,int t,bool exact){
 // Reverse search: the graph passed to prep is the original outgoing graph.
 auto [x,y]=prep(g,t,s,!exact);vector<Pair>h(g.size());
 I R=exact?INF:y[t].x,B=exact?INF:x[t].y;
 for(int u=1;u<int(g.size());u++)h[u]={min(x[u].x,R),min(y[u].y,B)};
 return h;
}
#include "diagnostic.inc"
#include "node.inc"
struct Driver {
 int s,t,method;
 unique_ptr<TCS>tc;
 unique_ptr<PathPlanner>pa;
 unique_ptr<NodePlanner>no;
 Front F;
 vector<Arc> waiting;
 int calls=0,restarts=0; I work=0;
 Driver(int a,int b,int m):s(a),t(b),method(m){}
 void update(const Snapshot&f,bool init,bool eager){
  if(!init){
   if(s!=t&&(f.g[s].empty()||f.r[t].empty())){F.clear();return;}
   bool dirty=false;
   if(!eager){
    for(auto &z:F)if(!check(z.second,z.first,f.g,s,t)){dirty=true;break;}
   }
   if(pa||no)waiting.insert(waiting.end(),f.delta.begin(),f.delta.end());
   if(!eager&&!dirty)return;
  }
  calls++;
  if(method<=1){
   if(!method){auto z=solve2(f.g,f.r,s,t,{},{},{},FULL,f.m/4);work=z.exp;F=move(z.paths);}
   else if(init){tc=make_unique<TCS>();F=tc->initial(f,s,t);}
   else{
    auto z=solve2(f.g,f.r,s,t,tc->d,tc->l,F,GUARD,f.m/4);
    F=move(z.paths);restarts+=z.restarted;
   }
  }else if(method==4||method==6){
   if(init){no=make_unique<NodePlanner>();no->init(f.g,s,t,method==6);}
   else no->process(f.g,f.r,waiting);
   F=no->compute(f.g,f.r);
  }else{
   if(init){pa=make_unique<PathPlanner>();pa->batch=method==3||method==27;pa->init(f.g,s,t,method==3||method==26,false);}
   else pa->process(f.g,waiting);
   F=pa->compute(f.g,f.r);
  }
  waiting.clear();
 }
};


#include "normalized.hpp"
struct Trial:Driver{
 using Driver::Driver;
 struct {I trigger,retry,arcs,exp,partial;}stats{};
 bool connected(const Snapshot& f){
  for(auto &w:F) if(check(w.second,w.first,f.g,s,t))return true;
  // Monotone deletions: a disconnected pair cannot reconnect.
  if(F.empty())return false;
  if(s==t)return true;
  vector<char> seen(f.g.size());
  vector<int> a{s},b{t};seen[s]=1;seen[t]=2;
  while(!a.empty()&&!b.empty()){
   bool front=a.size()<=b.size();
   auto &v=front?a:b;
   auto &g=front?f.g:f.r;
   int c=front?1:2;
   vector<int> next;
   for(int u:v)for(auto e:g[u]){
    if(!seen[e.v]){seen[e.v]=c;next.push_back(e.v);}
    else if(seen[e.v]!=c)return true;
   }
   v.swap(next);
  }
  return false;
 }
 void step(const Snapshot& f,bool init){
  work=0;stats={}; if(!init&&!connected(f)){F.clear();return;}
  if(method==2||method==3||method==26||method==27){I old=pa?pa->expansions:0;update(f,init,false);work=pa->expansions-old;return;}
  if(method==24){method=4;update(f,init,false);method=24;return;}
  if(method==0){update(f,init,false);return;}
  if(method==5||method==6){
   if(!init){
    if(s!=t&&(f.g[s].empty()||f.r[t].empty())){F.clear();return;}
    bool dirty=false;for(auto& [c,p]:F)if(!check(p,c,f.g,s,t)){dirty=true;break;}
    if(!dirty)return;
   }
   ++calls;auto [x,y]=prep(f.r,s,t,true);
   auto a=dispatch<true>(method==6?1:0,f.g,s,t,x,y,true);
   work=a.scans;F.clear();for(size_t i=0;i<a.costs.size();i++)F.emplace(a.costs[i],move(a.paths[i]));
   return;
  }
  if(init){tc=make_unique<TCS>();F=tc->initial(f,s,t);++calls;return;}
  int mode=method==15?NEST:method==30?H:method==31?UNLIMITED:method==32?HLEAN:method==33?BOTH:FREEQ;
  auto z=advancePolicy(method,F,*tc,f,s,t);
  stats={z.gate,z.retry,z.arcs,z.exp,z.part};work=z.exp;calls+=z.call;restarts+=z.stop;
 }
};

// Exact single-budget control. Reverse lexicographic endpoints are computed
// once per stage if needed. The heap searches for the first feasible goal
// in (estimated penalty,estimated length) order.
struct BudgetAnswer {Pair c{INF,INF}; Path path;};
struct Batch {
 const Snapshot& f;
 int s,t;
 unique_ptr<Sweep<true>> lengths;
 vector<Cost> y;
 int searches=0;
 Batch(const Snapshot& f_,int s_,int t_): f(f_),s(s_),t(t_){}
 BudgetAnswer extreme(const vector<Cost>& h){
  BudgetAnswer a{{h[s].x,h[s].y},{s}};
  while(a.path.back()!=t){
   int u=a.path.back();
   auto it=find_if(f.g[u].begin(),f.g[u].end(),[&](Edge e){return h[u].x==h[e.v].x+e.x && h[u].y==h[e.v].y+e.y;});
   assert(it!=f.g[u].end());a.path.push_back(it->v);
  }
  return a;
 }
 BudgetAnswer solve(I k){
  ++searches;
  if(!lengths){
   lengths=make_unique<Sweep<true>>(f.r,t);
   lengths->until(INF,s);
  }
  auto& x=lengths->d;
  if(x[s].x>k)return {};
  if(x[s].x==k||x[s].y==0)return extreme(x);
  if(y.empty())y=stableY(f.r,t,x[s].y);
  if(y[s].x<=k)return extreme(y);
  lengths->until(k);
  using State=tuple<I,I,int,int>;
  priority_queue<State,vector<State>,greater<State>> open;
  vector<I> closed(f.g.size(),INF);
  vector<Step> parents;
  open.emplace(y[s].y,x[s].x,s,-1);
  while(!open.empty()){
   auto [fy,fx,v,p]=open.top();open.pop();
   I a=fx-x[v].x,b=fy-y[v].y;
   if(closed[v]<=a)continue;
   closed[v]=a;
   if(v==t){
    BudgetAnswer out{{a,b},{t}};
    while(p>=0){out.path.push_back(parents[p].v);p=parents[p].parent;}
    reverse(out.path.begin(),out.path.end());return out;
   }
   int slot=parents.size();parents.push_back({v,p});
   for(auto e:f.g[v]){
    I aa=a+e.x,bb=b+e.y,xx=aa+x[e.v].x,yy=bb+y[e.v].y;
    if(xx<=k && yy<=x[s].y && aa<closed[e.v])open.emplace(yy,xx,e.v,slot);
   }
  }
  abort(); // shortest feasible path is always inside these cuts
 }
};
// Results point to validated witnesses. Neither method pays a caller-side copy.
struct Result{Pair c{INF,INF};const Path* p=nullptr;};
struct Service{
 int mode;
 struct Entry{I lo,hi;BudgetAnswer answer;int verified;};
 list<Entry> cache;
 TCS tc;Front F;
 array<Result,64> answers;
 int calls=0;
 Service(int m):mode(m){}
 void step(const Snapshot& f,int s,int t,int z,const vector<I>& limits){
  calls=0;
  if(mode!=0){
   if(!z){F=tc.initial(f,s,t);calls=1;}
   else calls=advancePolicy(mode==1?NEST:BOTH,F,tc,f,s,t).call;
   for(size_t i=0;i<limits.size();i++){
    auto pos=F.upper_bound({limits[i],INF});
    if(pos==F.begin())answers[i]={};
    else {--pos;answers[i]={pos->first,&pos->second};}
   }
   return;
  }
  Batch batch(f,s,t);
  for(size_t i=0;i<limits.size();i++){
   I k=limits[i];Entry* r=nullptr;
   for(auto it=cache.begin();it!=cache.end();){
    auto &a=*it;
    if(a.lo<=k&&k<=a.hi){
     if(a.verified!=z&&a.answer.c.first!=INF&&!check(a.answer.path,a.answer.c,f.g,s,t)){it=cache.erase(it);continue;}
     a.verified=z;r=&a;break;
    }
    ++it;
   }
   if(!r){
    auto a=batch.solve(k);
    I lo=a.c.first,hi=k;
    if(lo==INF){lo=0;hi=batch.lengths->d[s].x-1;}
    else if(!a.c.second||(!batch.y.empty()&&batch.y[s].x==lo&&batch.y[s].y==a.c.second))hi=INF;
    cache.push_front({lo,hi,move(a),z});r=&cache.front();
   }
   auto& a=r->answer;
   answers[i]=a.c.first==INF?Result{}:Result{a.c,&a.path};
  }
  calls=batch.searches;
 }
};
