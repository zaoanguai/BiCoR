#include "proto.inc"
using Clock=chrono::steady_clock;
void load(Snapshot& f,string file){
 ifstream in(file);int n,m;in>>n>>m;assert(in);f.g.resize(n+1);f.r.resize(n+1);
 for(int i=0;i<m;i++){
  int a,b,x,y;in>>a>>b>>x>>y;assert(in&&x>=0&&y>=0);if(a==b)continue;
  bool dup=false;for(auto e:f.g[a])if(e.v==b)dup=true;
  if(!dup){f.g[a].push_back({b,x,y});f.r[b].push_back({a,x,y});f.m++;}
 }
}
struct Oracle {
 // Reverse lexicographic shortest paths give a distance cutoff and admissible
 // remaining length. Enumerate forward labels by plain (distance,time).
 vector<Pair> d;vector<I> y;vector<int> used,seen;
 Oracle(int n):d(n,{INF,INF}),y(n,INF){}
 Pair endpoint(const Graph&r,int s,int t,bool flip,I limit){
  for(int v:used)d[v]={INF,INF};
  used.clear();used.push_back(t);d[t]={0,0};
  using L=tuple<I,I,int>; priority_queue<L,vector<L>,greater<L>> q;q.emplace(0,0,t);
  while(!q.empty()){
   auto [a,b,u]=q.top();q.pop();if(d[u]!=Pair{a,b})continue;
   if(flip&&u==s)break;
   for(auto e:r[u]){
    Pair p{a+(flip?e.y:e.x),b+(flip?e.x:e.y)};
    if(p.first>limit||p>=d[e.v])continue;
    if(d[e.v].first==INF)used.push_back(e.v);
    d[e.v]=p;q.emplace(p.first,p.second,e.v);
   }
  }
  return d[s];
 }
 vector<Pair> solve(const Snapshot&f,int s,int t){
  auto [fast,R]=endpoint(f.r,s,t,true,INF);
  if(fast==INF)return {};
  auto [len,B]=endpoint(f.r,s,t,false,R);
  assert(len<=R&&fast<=B);
  for(int v:seen)y[v]=INF;
  seen.clear();vector<Pair> out;
  using L=tuple<I,I,int>; priority_queue<L,vector<L>,greater<L>>q;q.emplace(0,0,s);
  while(!q.empty()){
   auto [a,b,u]=q.top();q.pop();
   if(y[u]<=b||y[t]<=b)continue;
   if(y[u]==INF)seen.push_back(u);
   y[u]=b;
   if(u==t){out.emplace_back(a,b);if(b==fast)break;continue;}
   for(auto e:f.g[u])if(a+e.x+d[e.v].first<=R&&b+e.y<=B&&b+e.y<min(y[e.v],y[t]))
    q.emplace(a+e.x,b+e.y,e.v);
  }
  assert(out.front()==Pair(len,B)&&out.back()==Pair(R,fast));
  return out;
 }
};
bool valid(const Front&F,const vector<Pair>&gold,const Snapshot&f,int s,int t){
 if(F.size()!=gold.size())return false;
 int j=0;for(auto&[c,p]:F)if(c!=gold[j++]||!check(p,c,f.g,s,t))return false;
 return true;
}
