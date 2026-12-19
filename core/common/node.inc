// Node-based MOD*-style Bellman control using Ren et al. Eq. (2).
// Whole G-sets are backed up, using an eager invalidation pass on deletion.
// After loss of support, propagate invalidation to predecessors BEFORE additions.
// This is a fixed-start deletion adaptation, not an original MOD* Lite binary.
struct NodePlanner{
 using Set=vector<Pair>;
 vector<Set> V,G;
 vector<Pair> h;
 vector<int> version;
 using Key=tuple<Pair,int,int>;
 vector<Key> open;
 int s,t;long long expansions=0,removed=0;
 static bool covers(const Set&v,Pair c){
  auto it=upper_bound(v.begin(),v.end(),Pair{c.first,INF});
  return it!=v.begin()&&prev(it)->second<=c.second;
 }
 void queue(int u){
  version[u]++;
  if(G[u]==V[u])return;
  for(auto c:G[u])if(!covers(V[u],c)){
   open.emplace_back(plusC(c,h[u]),u,version[u]);
   push_heap(open.begin(),open.end(),greater<Key>());break;
  }
 }
 void backup(int u,const Graph&g){
  if(u==t)return;
  auto&z=G[u];z.clear();
  for(auto e:g[u])for(auto c:V[e.v])z.push_back(extend(c,e));
  sort(z.begin(),z.end());
  I best=INF;int n=0;
  for(auto c:z)if(c.second<best){z[n++]=c;best=c.second;}
  z.resize(n);queue(u);
 }
 void init(const Graph&g,int a,int b,bool exact){
  s=a;t=b;V.resize(g.size());G.resize(g.size());version.resize(g.size());
  h=heuristic(g,s,t,exact);G[t]={{0,0}};queue(t);
 }
 void process(const Graph&g,const Graph&r,const vector<Arc>&changes){
  vector<int> todo;
  for(auto [u,v]:changes)todo.push_back(u);
  while(!todo.empty()){
   int u=todo.back();todo.pop_back();if(u==t)continue;
   // No stale vector may remain as a solution filter. Keep exact support
   // from any surviving neighbor, including a tied substitute.
   auto &v=V[u];int n=0;
   for(auto c:v){
    for(auto e:g[u])if(binary_search(V[e.v].begin(),V[e.v].end(),Pair{c.first-e.x,c.second-e.y})){
     v[n++]=c;break;
    }
   }
   if(n<int(v.size())){
    removed+=v.size()-n;v.resize(n);
    for(auto e:r[u])todo.push_back(e.v);
   }
   backup(u,g);
  }
 }
 Front compute(const Graph&g,const Graph&r){
  vector<Key> later;
  while(!open.empty()){
   pop_heap(open.begin(),open.end(),greater<Key>());auto [f,u,w]=open.back();open.pop_back();
   if(version[u]!=w)continue;
   if(covers(V[s],f)){
    bool needed=false;
    for(auto c:G[u])if(!covers(V[u],c)&&!covers(V[s],plusC(c,h[u]))){needed=true;break;}
    if(!needed){later.emplace_back(f,u,w);continue;}
   }
   V[u]=G[u];expansions++;
   for(auto e:r[u])backup(e.v,g);
  }
  open.swap(later);make_heap(open.begin(),open.end(),greater<Key>());
  Front out;
  for(auto c:V[s]){
   int u=s;auto &p=out[c];p.push_back(u);
   while(u!=t){
    bool found=false;
    for(auto e:g[u]){
     Pair z={c.first-e.x,c.second-e.y};
     if(binary_search(V[e.v].begin(),V[e.v].end(),z)){
      c=z;u=e.v;p.push_back(u);found=true;break;
     }
    }
    assert(found);
   }
  }
  return out;
 }
};
