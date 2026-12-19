// Use a heap for the secondary reverse pass inside a scalar tie batch.
// Zero-secondary arcs may activate another vertex of the current batch.
vector<Cost> stableY(const Graph&r,int t,I bound){
 Q q; q.put(0,t);
 vector<Cost> d(r.size(),{INF,INF}); d[t]={0,0};
 using Tie=pair<I,int>;
 priority_queue<Tie,vector<Tie>,greater<Tie>> h;
 while(q.pending){
  I k=q.next();if(k>bound)break;
  auto &b=q.bin[0];
  for(auto z:b)if(d[z.v].y==k)h.emplace(d[z.v].x,z.v);
  q.pending-=b.size();b.clear();
  while(!h.empty()){
   auto [x,v]=h.top();h.pop();if(x!=d[v].x)continue;
   for(auto e:r[v]){
    auto& c=d[e.v];I b=k+e.y,a=x+e.x;
    if(b>bound||!(b<c.y||(b==c.y&&a<c.x)))continue;
    if(b==k)h.emplace(a,e.v);
    else if(b!=c.y)q.put(b,e.v);
    c={a,b};
   }
  }
 }
 return d;
}
