#include <bits/stdc++.h>
using Triple=std::tuple<int,long long,long long>;
std::vector<Triple> traceSet;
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
 vector<Label>& next(){
  if(!b[0].size()){
   int i=1;while(!b[i].size())++i;
   last=min_element(b[i].begin(),b[i].end(),[](Label a,Label d){return a.k<d.k;})->k;
   for(auto x:b[i])b[id(x.k)].push_back(x);
   b[i].clear();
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
Out solve2(const Graph&g,const Graph&r,int s,int t,const vector<Cost>&d,const vector<Cost>&l,const Front&old,Mode mode,I budget,bool initial=false){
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
  auto& bin=q.next();I k=q.last;cap=min(cap,windows.cap(k));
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
    assert(mode!=FULL);save({k,c,v,link[v]},c);cap=c;continue;
   }
   if(mode==GUARD&&out.arcs+I(g[v].size())>budget){
    auto z=solve2(g,r,s,t,d,l,old,FULL,budget);
    z.arcs+=out.arcs;z.exp+=out.exp;z.restarted=1;
    return z;
   }
   traceSet.emplace_back(v,k-X[v].x,c);int idx=trace.size();trace.push_back({v,link[v]});out.exp++;out.arcs+=g[v].size();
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

#ifdef TRACK
// Separate, untimed build. Count requested bytes, not malloc size classes or RSS.
static long long liveBytes=0;
struct alignas(max_align_t) Header{size_t n;};
void* operator new(size_t n){
 auto p=static_cast<Header*>(malloc(sizeof(Header)+n));if(!p)throw bad_alloc();
 p->n=n;liveBytes+=n;return p+1;
}
void operator delete(void* p)noexcept{
 if(!p)return;auto a=static_cast<Header*>(p)-1;liveBytes-=a->n;free(a);
}
void operator delete(void* p,size_t)noexcept{::operator delete(p);}
void* operator new[](size_t n){return ::operator new(n);}
void operator delete[](void*p)noexcept{::operator delete(p);}
void operator delete[](void*p,size_t)noexcept{::operator delete(p);}
#else
static constexpr long long liveBytes=0;
#endif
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
#include "path.inc"
#include "node.inc"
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
struct Driver {
 int s,t,method;
 unique_ptr<TCS>tc;
 unique_ptr<PathPlanner>pa;
 unique_ptr<NodePlanner>no;
 Front F;
 vector<Arc> waiting;
 int calls=0,restarts=0;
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
  if(method<=1||method==7){
   if(!method)F=solve2(f.g,f.r,s,t,{},{},{},FULL,f.m/4).paths;
   else if(init){tc=make_unique<TCS>();F=tc->initial(f,s,t);}
   else{
    if(method==7){
     // Any nonempty suffix pays at least the cheapest remaining terminal arc.
     I floor=INF;
     for(auto e:f.r[t])floor=min(floor,I(e.y));
     if(floor>0)for(int v=1;v<int(tc->l.size());v++)if(v!=t)
       tc->l[v].y=max(tc->l[v].y,floor);
    }
    auto z=solve2(f.g,f.r,s,t,tc->d,tc->l,F,GUARD,f.m/4);
    F=move(z.paths);restarts+=z.restarted;
   }
  }else if(method==4||method==6){
   if(init){no=make_unique<NodePlanner>();no->init(f.g,s,t,method==6);}
   else no->process(f.g,f.r,waiting);
   F=no->compute(f.g,f.r);
  }else{
   if(init){pa=make_unique<PathPlanner>();pa->init(f.g,s,t,method!=2,method==5);}
   else pa->process(f.g,waiting);
   F=pa->compute(f.g,f.r);
  }
  waiting.clear();
 }
};
long long ns(){
 timespec x;clock_gettime(CLOCK_PROCESS_CPUTIME_ID,&x);return x.tv_sec*1000000000LL+x.tv_nsec;
}
struct Row{
 int calls,restarts,correct,count;long long dt,bytes;
};

// Compute every efficient prefix by plain lexicographic Dijkstra in prefix cost.
// No heuristic, window, goal cap or solution bound. Do not propagate past t.
std::vector<Triple> enumeratePrefixes(const Graph& g,int s,int t,vector<Pair>& front){
 using K=tuple<I,I,int>;
 priority_queue<K,vector<K>,greater<K>> q;
 vector<I> best(g.size(),INF);vector<Triple> result;
 q.emplace(0,0,s);
 while(!q.empty()){
  auto [a,c,u]=q.top();q.pop();
  if(c>=best[u])continue;
  best[u]=c;
  if(u==t){front.emplace_back(a,c);continue;}
  result.emplace_back(u,a,c);
  for(auto e:g[u])if(c+e.y<best[e.v])q.emplace(a+e.x,c+e.y,e.v);
 }
 return result;
}
vector<I> scalar(const Graph&r,int t,bool penalty){
 priority_queue<Pair,vector<Pair>,greater<Pair>> q;
 vector<I> d(r.size(),INF);d[t]=0;q.emplace(0,t);
 while(!q.empty()){
  auto [k,u]=q.top();q.pop();if(k!=d[u])continue;
  for(auto e:r[u]){
   I next=k+(penalty?e.y:e.x);
   if(next<d[e.v]){d[e.v]=next;q.emplace(next,e.v);}
  }
 }
 return d;
}
bool dom(Pair a,Pair b){return a.first<=b.first&&a.second<=b.second;}
