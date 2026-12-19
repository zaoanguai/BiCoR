// Local implementation of Skyler et al., AAAI 2026, Algorithms 1--4.
// Fresh queries also use both known lexicographic endpoints as cutoffs.
// With retained heuristics no old endpoint is assumed feasible.
enum Order {LEX1,LEX2,MINIMUM,MAXIMUM};
struct Prev {int v,prev;};
struct Answer {I scans=0;vector<pair<I,I>> costs;vector<vector<int>> paths;};
struct Axes {
 I a=0,b=0,p=1,q=1;
 // Multiply both normalized keys by a common positive denominator.
 pair<I,I> key(I x,I y)const{return {(x-a)*q,(y-b)*p};}
 void safe(I x,I y)const{
  assert((__int128(x)-a)*q<=LLONG_MAX && (__int128(y)-b)*p<=LLONG_MAX);
  assert((__int128(x)-a)*q>=LLONG_MIN && (__int128(y)-b)*p>=LLONG_MIN);
 }
};
template<Order K,bool paths> struct Entry{
 I x,y; int v,parent;
};
template<Order K,bool paths> struct Compare{
 Axes scale;
 using Node=Entry<K,paths>;
 pair<I,I> key(const Node& n)const{
  auto [x,y]=scale.key(n.x,n.y);
  if constexpr(K==LEX1)return {x,y};
  if constexpr(K==LEX2)return {y,x};
  if constexpr(K==MINIMUM)return {min(x,y),max(x,y)};
  return {max(x,y),min(x,y)};
 }
 bool operator()(const Node& a,const Node& b)const{
  auto a1=key(a),b1=key(b);
  return a1!=b1?a1>b1:a.v>b.v;
 }
};
template<Order K,bool paths>Answer bos(const Graph& g,int s,int t,const vector<Cost>& X,const vector<Cost>& Y,bool fresh){
 Answer ans;
 if(X[s].x==INF)return ans;
 I R=INF,B=INF;
 if(fresh){
  R=Y[s].x; B=X[s].y;
  auto endpoint=[&](const vector<Cost>& h){
   ans.costs.emplace_back(h[s].x,h[s].y);
   if constexpr(paths){
    vector<int> path{s};
    while(path.back()!=t){
     int v=path.back();
     auto it=find_if(g[v].begin(),g[v].end(),[&](Edge e){
      return h[e.v].x+e.x==h[v].x&&h[e.v].y+e.y==h[v].y;
     });
     assert(it!=g[v].end());path.push_back(it->v);
    }
    ans.paths.push_back(move(path));
   }
  };
  endpoint(X);
  if(R==X[s].x)return ans;
  endpoint(Y);
 }
 using State=conditional_t<(K==LEX1||K==LEX2),I,Cost>;
 State unset;
 if constexpr(is_same_v<State,I>)unset=INF;else unset={INF,INF};
 vector<State> lim(g.size(),unset);
 auto dominated=[&](I x,I y,int v){
  const auto& a=lim[v];
  if constexpr(K==LEX1)return y>=a;
  else if constexpr(K==LEX2)return x>=a;
  else if constexpr(K==MINIMUM)return x>=a.x||y>=a.y;
  else return x>=a.x&&y>=a.y;
 };
 Axes scale;
#ifdef NORMALIZE
 if constexpr(K==MINIMUM||K==MAXIMUM){
  if(s!=t&&!g[s].empty()){
   I a=INF,b=INF;
   for(auto e:g[s]){a=min(a,I(e.x));b=min(b,I(e.y));}
   // On a cache hit the old endpoint costs are used only as scale anchors.
   scale={a,b,max(1LL,Y[s].x-a),max(1LL,X[s].y-b)};
  }
 }
#endif
 using Node=Entry<K,paths>;
 priority_queue<Node,vector<Node>,Compare<K,paths>> q(Compare<K,paths>{scale});
 scale.safe(X[s].x,Y[s].y);
 vector<Prev> trace;
 q.push({X[s].x,Y[s].y,s,-1});
 while(!q.empty()){
  auto [x,y,v,parent]=q.top();q.pop();
  if(dominated(x,y,t)||dominated(x,y,v))continue;
  auto& a=lim[v];
  if constexpr(K==LEX1)a=y;
  else if constexpr(K==LEX2)a=x;
  else if constexpr(K==MINIMUM){
   auto [u,w]=scale.key(x,y);
   if(u<=w)a.y=y;
   if(w<=u)a.x=x;
  }else a={min(x,a.x),min(y,a.y)};
  if(v==t){
   ans.costs.emplace_back(x,y);
   if constexpr(paths){
    vector<int> p{t};
    for(int i=parent;i>=0;i=trace[i].prev)p.push_back(trace[i].v);
    reverse(p.begin(),p.end());ans.paths.push_back(move(p));
   }
   continue;
  }
  ans.scans++;
  int idx=-1;
  if constexpr(paths){assert(trace.size()<INT_MAX);idx=trace.size();trace.push_back({v,parent});}
  I u=x-X[v].x,c=y-Y[v].y;
  for(auto e:g[v]){
   I j=u+e.x+X[e.v].x,k=c+e.y+Y[e.v].y;
   if(j>=R||k>=B||dominated(j,k,t)||dominated(j,k,e.v))continue;
   scale.safe(j,k);
   q.push({j,k,e.v,idx});
  }
 }
 return ans;
}
template<bool paths> Answer dispatch(int order,const Graph&g,int s,int t,const vector<Cost>&X,const vector<Cost>&Y,bool fresh){
 switch(order){
  case 0:return bos<LEX1,paths>(g,s,t,X,Y,fresh);
  case 1:return bos<LEX2,paths>(g,s,t,X,Y,fresh);
  case 2:return bos<MINIMUM,paths>(g,s,t,X,Y,fresh);
  case 3:return bos<MAXIMUM,paths>(g,s,t,X,Y,fresh);
  default:abort();
 }
}
