// compute lexicographic distances using monotone integer queues; all keys at
// one scalar distance are drained before increasing the last key.
struct Record{I key;int v;};
struct Q{
 vector<Record> bin[65];I last=0;size_t pending=0;
 unsigned idx(I k){return k==last?0:64-__builtin_clzll(k^last);}
 void put(I k,int v){bin[idx(k)].push_back({k,v});++pending;}
 I next(){
  if(bin[0].empty()){
   int j=1;while(bin[j].empty())++j;
   I k=INF;for(auto a:bin[j])k=min(k,a.key);last=k;
   for(auto a:bin[j])bin[idx(a.key)].push_back(a);
   bin[j].clear();
  }
  return last;
 }
};
template<bool primary>struct Sweep{
 const Graph& r;vector<Cost> d;Q q;
 Sweep(const Graph& r,int t):r(r),d(r.size(),{INF,INF}){q.put(0,t);d[t]={0,0};}
 I key(Cost a){return primary?a.x:a.y;}
 void until(I bound,int target=-1){
  while(q.pending){
   I k=q.next();if(k>bound)break;
   auto& b=q.bin[0];
   while(!b.empty()){
    int v=b.back().v;b.pop_back();--q.pending;
    auto a=d[v];if(key(a)!=k)continue;
    for(auto e:r[v]){
     auto& c=d[e.v];Cost w{a.x+e.x,a.y+e.y};
     if(primary?w<c:tie(w.y,w.x)<tie(c.y,c.x)){
      // Positive primary edges fix ties before extraction. Zero secondary
      // edges can improve a tie in this batch and require another scan.
      if(key(c)!=key(w)||(!primary && key(w)==k))q.put(key(w),e.v);
      c=w;
     }
    }
   }
   if(target>=0&&key(d[target])<=k)break;
  }
 }
};
#include "stable.inc"
pair<vector<Cost>,vector<Cost>> prep(const Graph&r,int s,int t,bool bounded){
 Sweep<true> x(r,t); Sweep<false> y(r,t);
 x.until(INF,bounded?s:-1);
 I b=bounded?x.d[s].y:INF;
 y.d=stableY(r,t,b);
 I R=bounded?y.d[s].x:INF;
 if(bounded)x.until(R);
 // Entries beyond these thresholds may be tentative. All consumers
 // reject them by the primary endpoint and first strict budget cap.
 return {move(x.d),move(y.d)};
}
