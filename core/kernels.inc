namespace freshL2 {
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
    meter.reverse+=r[v].size();for(auto e:r[v]){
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
   meter.reverse+=r[v].size();for(auto e:r[v]){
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

pair<vector<Cost>,vector<Cost>> prep(const Graph&r,int s,int t,bool bounded){
 Sweep<true> x(r,t); Sweep<false> y(r,t);
 x.until(INF,bounded?s:-1);
 I b=bounded?x.d[s].y:INF;
 y.d=freshL2::stableY(r,t,b);
 I R=bounded?y.d[s].x:INF;
 if(bounded)x.until(R);
 // Entries beyond these thresholds may be tentative. All consumers
 // reject them by the primary endpoint and first strict budget cap.
 return {move(x.d),move(y.d)};
}

template<Order K,bool paths>Answer search(I rx,I by,vector<I>* reusable,const Graph& g,int s,int t,const vector<Cost>& X,const vector<Cost>& Y,bool fresh){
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
  R=min(R,rx);B=min(B,by);
 }
 using State=conditional_t<(K==LEX1||K==LEX2),I,Cost>;
 State unset;
 if constexpr(is_same_v<State,I>)unset=INF;else unset={INF,INF};
 vector<State> dense;
 if(!reusable)dense.assign(g.size(),unset);
 auto& lim=reusable?*reusable:dense;
 vector<int> used;
 if(X[s].x>=R||Y[s].y>=B)return ans;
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
  auto& a=lim[v]; if(reusable&&a==unset)used.push_back(v);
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
  ans.scans++;meter.edges+=g[v].size();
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
 if(reusable)for(int v:used)lim[v]=unset;
 return ans;
}

}
Out maskedTCS(const Mask& mask,bool projected,I floorY,const Graph&g,const Graph&r,int s,int t,const vector<Cost>&d,const vector<Cost>&l,const Front&old,Mode mode,I budget,bool initial=false,bool suspend=false,int flags=0,I renew=0,I ceiling=INF){
 Out out;
 const auto& X=d;const auto& Y=l;
 I cap=mask.by,R=Y[s].x;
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
 save({R,0,s,-1},Y[s].y,true); R=min(R,mask.rx);
 Pending q;
 if(X[s].x<R)q.add({X[s].x,0,s,-1});
 vector<int> heap;
 auto cmp=[&](int i,int j){return X[i].x<X[j].x;};
 while(q.count){
  auto& bin=q.next(flags,[&](const Label& z){
   return z.c<access(z.v).value&&z.c+lb(z.v)<cap;
  });I k=q.last;if(projected)cap=min(cap,mask.gap.cap(k));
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
