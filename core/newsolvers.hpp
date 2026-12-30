// In namespace ext. Reimplementations for the common mutable adjacency lists,
// positive first costs, nonnegative second. No bound is reused across queries.
// All distance preparation, path reconstruction and index updates are timed.
struct BiPrep {
 // BDA+ sec. 4.2: settle source in both orders, then finish bounded
 // searches. Only finish second through vertices settled by first.
 static void bounded(Scratch &w,const Graph &g,int s,int t){
  auto &x=w.x,&y=w.y;
  for(int i:w.used)x[i]=y[i]={INF,INF};
  w.used.clear();w.used.push_back(t);
  Q q1,q2;x[t]=y[t]={0,0};q1.put(0,t);q2.put(0,t);
  auto run=[&](auto first,Q&q,I cap,bool stop,I radius){
   constexpr bool X=decltype(first)::value;
   auto& d=X?x:y;
   while(q.pending){
    I k=q.next();if(k>cap)break;
    auto &b=q.bin[0];
    while(!b.empty()){
     int i=b.back().v;b.pop_back();--q.pending;Cost a=d[i];
     if((X?a.x:a.y)!=k||(!X&&x[i].x>radius))continue;
     meter.reverse+=g[i].size();
     for(auto e:g[i]){
      Cost c{a.x+e.x,a.y+e.y};auto &p=d[e.v];
      if(X?c<p:tie(c.y,c.x)<tie(p.y,p.x)){
       if(x[e.v].x==INF&&y[e.v].x==INF)w.used.push_back(e.v);
       if(X?p.x!=c.x:(p.y!=c.y||c.y==k))q.put(X?c.x:c.y,e.v);
       p=c;
      }
     }
    }
    if(stop&&(X?x[s].x:y[s].y)<=k)break;
   }
  };
  run(true_type{},q1,INF,true,INF);if(x[s].x==INF)return;
  run(false_type{},q2,x[s].y,true,INF);assert(y[s].y<=x[s].y);
  if(x[s].x==y[s].x)return;
  run(true_type{},q1,y[s].x,false,INF);
  run(false_type{},q2,x[s].y,false,y[s].x);
 }
};
struct Answer { I x,y;int v,parent;Cost g; };
struct Finalize {
 vector<Answer> sol;
 void add(I x,I y,int i,int p,Cost g){
  if(!sol.empty()&&sol.back().x==x){assert(y<sol.back().y);sol.pop_back();}
  assert(sol.empty()||(x>sol.back().x&&y<sol.back().y));
  sol.push_back({x,y,i,p,g});++joins;
 }
 template<class Recover> Front finish(const Snapshot&f,Scratch&w,int t,Recover recover){
  Front out;
  for(auto a:sol){
   Path path=recover(a);linkPath(path,w.x,f.g,t);
   out.emplace(Pair{a.x,a.y},move(path));
  }
  return out;
 }
};
// Ahmadi et al., ESA 2021, Alg. 2, forward only, lexicographic heap.
struct Enhanced {
 vector<I> best;vector<int> touched;vector<pair<int,int>> parents;
 explicit Enhanced(int n):best(n,INF){}
 Front solve(const Snapshot&f,int s,int t,Scratch&w){
  auto &x=w.x,&y=w.y;
  for(int v:touched)best[v]=INF;
  touched.clear();parents.clear();Finalize out;
  priority_queue<Node> q;q.push({x[s].x,y[s].y,0,0,s,-1});
  I U=INF,R=y[s].x;
  while(!q.empty()){
   auto a=q.top();q.pop();int v=a.v;
   if(a.f1>R)break;
   if(a.g2>=best[v]||a.f2>=U)continue;
   if(best[v]==INF)touched.push_back(v);
   best[v]=a.g2;
   if(a.g2+x[v].y<U){
    U=a.g2+x[v].y;out.add(a.f1,U,v,a.par,{a.g1,a.g2});
    if(x[v].x==y[v].x)continue;
   }
   int p=parents.size();parents.emplace_back(v,a.par);++meter.scans;
   meter.edges+=f.g[v].size();
   for(auto e:f.g[v]){
    I i=a.g1+e.x,j=a.g2+e.y;
    if(j>=best[e.v])continue;
    I l=i+x[e.v].x,h=j+y[e.v].y;
    if(l<=R&&h<U)q.push({l,h,i,j,e.v,p});
   }
  }
  return out.finish(f,w,t,[&](Answer a){
   Path p{a.v};for(int j=a.parent;j>=0;j=parents[j].second)p.push_back(parents[j].first);
   reverse(p.begin(),p.end());return p;
  });
 }
};
// Node-indexed binary heap for T-BDA. BDA+ uses intrusive buckets.
struct Candidate{
 I x=INF,y=INF;int par=-1,prev=-1,next=-1;
};
struct THeap{
 vector<int> a; vector<Candidate>&c;
 THeap(vector<Candidate>&c):c(c){}
 bool less(int i,int j){return tie(c[i].x,c[i].y,i)<tie(c[j].x,c[j].y,j);}
 void set(int k,int i){a[k]=i;c[i].prev=k;}
 void offer(int i,I x,I y,int p){
  auto &v=c[i];int k=v.prev;if(k<0){k=a.size();a.push_back(i);}
  v.x=x;v.y=y;v.par=p;
  while(k>0&&less(i,a[(k-1)/2])){set(k,a[(k-1)/2]);k=(k-1)/2;}
  set(k,i);
 }
 int pop(){
  if(a.empty())return -1;
  int i=a[0],last=a.back();a.pop_back();int k=0,n=a.size();
  while(k*2+1<n){
   int b=k*2+1;if(b+1<n&&less(a[b+1],a[b]))b++;
   if(!less(a[b],last))break;
   set(k,a[b]);k=b;
  }
  if(n)set(k,last);
  return i;
 }
};
// BDA+ Sec. 5.1. Exact two-level buckets. Bit hierarchy at level two.
struct Bits{
 vector<vector<uint64_t>> a;
 Bits(int n){do{n=(n+63)/64;a.emplace_back(n,0);}while(n>1);}
 void mark(int i,bool set){
  for(auto& b:a){
   auto &z=b[i>>6];auto m=uint64_t(1)<<(i&63);bool old=z;
   if(set)z|=m;else z&=~m;
   if(bool(z)==old)break;
   i>>=6;
  }
 }
 int first(){
  if(!a.back()[0])return -1;
  int i=0;for(int k=int(a.size())-1;k>=0;k--)i=i*64+__builtin_ctzll(a[k][i]);
  return i;
 }
};
struct TwoLevel{
 vector<int> hi,lo;Bits mask;I F,X,Y;
 vector<Candidate>&c;
 TwoLevel(vector<Candidate>&c,I x,I y,I dx,I dy):hi(dx+1,-1),lo(dy+1,-1),mask(dy+1),F(x),X(x),Y(y),c(c){}
 void insert(int i){
  auto &v=c[i];bool low=v.x==F;int &h=low?lo[v.y-Y]:hi[v.x-X];
  if(h>=0)c[h].prev=i;else if(low)mask.mark(v.y-Y,true);
  v.prev=-1;v.next=h;h=i;
 }
 void detach(int i){
  auto &v=c[i];bool low=v.x==F;
  if(v.prev>=0)c[v.prev].next=v.next;
  else{
   int &h=low?lo[v.y-Y]:hi[v.x-X];h=v.next;
   if(h<0&&low)mask.mark(v.y-Y,false);
  }
  if(v.next>=0)c[v.next].prev=v.prev;
 }
 void offer(int i,I x,I y,int p){
  auto&v=c[i];assert(x>=F&&x-X<I(hi.size())&&y>=Y&&y-Y<I(lo.size()));
  if(v.x==x&&x>F){v.y=y;v.par=p;return;}
  if(v.x!=INF)detach(i);
  v.x=x;v.y=y;v.par=p;insert(i);
 }
 int pop(){
  int k=mask.first();
  if(k<0){
   do{++F;if(F-X>=I(hi.size()))return -1;}while(hi[F-X]<0);
   int h=hi[F-X];hi[F-X]=-1;
   while(h>=0){int next=c[h].next;insert(h);h=next;}
   k=mask.first();assert(k>=0);
  }
  int i=lo[k];detach(i);return i;
 }
};
// T-BDA App. A (heap, gamma, successful propagations only);
// BDA+ Algs. 1-3 (active incoming arcs, no permanent parent pointers).
struct Both {
 struct Inc{int src,dx,dy;size_t pos;};
 struct State{
  int v;I gamma;vector<Cost> perm;vector<int> path;vector<Inc> in;
  void reset(int i){v=i;gamma=INF;perm.clear();in.clear();path.clear();}
 };
 vector<int> slot;vector<State> state;vector<Candidate> c;int count=0;
 vector<pair<int,int>> pred;
 Both(int n):slot(n,-1){}
 int get(int i){
  int &id=slot[i];if(id>=0)return id;
  id=count++;
  if(id==int(c.size())){state.emplace_back();c.emplace_back();}
  state[id].reset(i);c[id]={};return id;
 }
 template<bool Plus,class QueueType>
 Front solve(const Snapshot& f,int s,int t,Scratch&w,QueueType &queue){
  for(int j=0;j<count;j++)slot[state[j].v]=-1;
  count=0;pred.clear();auto &x=w.x,&y=w.y;
  Finalize out;I R=y[s].x,U=x[s].y;
  out.add(x[s].x,U,s,-1,{0,0});
  queue.offer(get(s),x[s].x,y[s].y,-1);
  auto active=[&](int v,int src){
   auto &ar=state[v].in;
   for(auto &e:ar)if(e.src==src)return;
   for(auto e:f.r[state[v].v])if(e.v==state[src].v){
    ar.push_back({src,e.x,e.y,0});return;
   }
   assert(false);
  };
  while(true){
   int i=queue.pop();if(i<0)break;
   auto a=c[i];c[i]={};
   int v=state[i].v;Cost g{a.x-x[v].x,a.y-y[v].y};
   assert(g.y<state[i].gamma);
   state[i].gamma=g.y;
   if constexpr(Plus)state[i].perm.push_back(g);
   auto shortcut=[&](){
    if(g.y+x[v].y<U){U=g.y+x[v].y;out.add(a.x,U,v,a.par,g);}
   };
   if constexpr(Plus)shortcut();
   if(v!=s){
    auto &ar=state[i].in;
    if constexpr(!Plus){
     if(ar.empty())for(auto e:f.r[v])ar.push_back({e.v,e.x,e.y,0});
    }
    I nx=INF,ny=INF;int parent=-1;
    for(size_t k=0;k<ar.size();){
     auto &e=ar[k];int h=Plus?e.src:slot[e.src];
     if(h<0){++k;continue;}
     auto &src=state[h];bool keep=false;
     if(!Plus||(e.dy<g.y&&e.dy+y[v].y<U)){
      while(e.pos<src.perm.size()){
       auto z=src.perm[e.pos];I b=z.y+e.dy,d=z.x+e.dx;
       if(d+x[v].x>R)break;
       if(b>=g.y||b+y[v].y>=U||d<=g.x){++e.pos;continue;}
       if(tie(d,b)<tie(nx,ny)){
        nx=d;ny=b;
        if constexpr(Plus)parent=h;
        else parent=src.path[e.pos];
       }
       keep=true;break;
      }
     }
     if(Plus&&!keep){e=ar.back();ar.pop_back();}else ++k;
    }
    if(nx<INF)queue.offer(i,nx+x[v].x,ny+y[v].y,parent);
   }
   if constexpr(!Plus){if(a.y>=U)continue;shortcut();}
   if(x[v].x==y[v].x)continue;
   ++meter.scans;meter.edges+=f.g[v].size();
   bool success=false;int par=Plus?i:int(pred.size());
   for(auto e:f.g[v]){
    I dx=g.x+e.x,dy=g.y+e.y;
    I fx=dx+x[e.v].x,fy=dy+y[e.v].y;
    if(fx>R||fy>=U)continue;
    int j=get(e.v);if(dy>=state[j].gamma)continue;
    success=true;auto &old=c[j];
    if(tie(old.x,old.y)<=tie(fx,fy)){
     if(Plus&&fy<old.y)active(j,i);
     continue;
    }
    if(Plus&&old.y<fy)active(j,old.par);
    queue.offer(j,fx,fy,par);
   }
   if(!Plus&&success){
    state[i].perm.push_back(g);state[i].path.push_back(par);
    pred.emplace_back(v,a.par);
   }
  }
  return out.finish(f,w,t,[&](Answer a){
   Path path{a.v};
   if constexpr(Plus){
    // First costs strictly decrease in reverse, so DFS needs no cycle marks.
    int j=a.v;Cost z=a.g;
    while(j!=s){
     bool found=false;
     for(auto e:f.r[j]){
      int id=slot[e.v];if(id<0)continue;
      auto &l=state[id].perm;Cost q{z.x-e.x,z.y-e.y};
      if(binary_search(l.begin(),l.end(),q)){
       z=q;j=e.v;path.push_back(j);found=true;break;
      }
     }
     assert(found);
    }
   }else for(int j=a.parent;j>=0;j=pred[j].second)path.push_back(pred[j].first);
   reverse(path.begin(),path.end());return path;
  });
 }
};
struct More{
 string m;unique_ptr<Both> bi;unique_ptr<Enhanced> enhanced;
 More(string m,int n):m(m){if(m=="enh")enhanced=make_unique<Enhanced>(n);else bi=make_unique<Both>(n);}
 Front solve(const Snapshot& f,int s,int t,Scratch&w){
  if(m=="plus")BiPrep::bounded(w,f.r,s,t);
  else w.setup(f.r,t,{s},nullptr);
  auto L=w.x[s],R=w.y[s];if(L.x==INF)return {};
  if(L.x==R.x){Path p{s};linkPath(p,w.x,f.g,t);return {{{L.x,L.y},move(p)}};}
  if(m=="enh")return enhanced->solve(f,s,t,w);
  if(m=="tbda"){THeap q(bi->c);return bi->solve<false>(f,s,t,w,q);}
  TwoLevel q(bi->c,L.x,R.y,R.x-L.x,L.y-R.y);
  return bi->solve<true>(f,s,t,w,q);
 }
};
