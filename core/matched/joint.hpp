#pragma once
#include "base.hpp"
// Reverse sweeps use one reusable pair of dense scratch arrays for the process.
// At rest only values strictly below a group-wide clipping threshold survive.
struct Bound {
 I rx=0,by=0,volume=0;
 struct Cell{int v,next;I x,y;};
 vector<Cell> a;
 vector<int> buckets;
 size_t bucket(int v)const{return (uint32_t(v)*2654435761u)&(buckets.size()-1);}
 Cost get(int v)const{
  for(int j=buckets[bucket(v)];j>=0;j=a[j].next)if(a[j].v==v)return {a[j].x,a[j].y};
  return {rx,by};
 }
 void put(int v,I x,I y){
  int &slot=buckets[bucket(v)];a.push_back({v,slot,x,y});slot=int(a.size())-1;
 }
 I bytes()const{return a.capacity()*sizeof(Cell)+buckets.capacity()*sizeof(int);}
};
// Independent switches. Per-query allowances still batch all fallback rows.
bool pooling=true,truncateRegion=true,connectivity=true,refresh=false,bulk=false;
int divisor=2,shuffleSeed=0;
bool groupProbe=false;
constexpr int maxProbe=64;
struct Meter{
 I visited=0,raised=0,freed=0,probes=0,complete=0,excluded=0,probeEdges=0,late=0,unreachable=0;
 I scans=0,edges=0,retry=0,groups=0,restarts=0,reverse=0,discard=0;
} meter;
bool disableFloor=false,settleEarly=true,changeOrder=false;
int policy=4; // 0 = A, 1 = B, 2 = projected
using Triple=tuple<int,I,I>;
vector<Triple>* recorder=nullptr;
#include "mask.hpp"
#include "fresh_control.hpp"
struct Scratch{
 vector<Cost> x,y;
 vector<int> used;
 vector<unsigned char> tag;
 explicit Scratch(int n):x(n,{INF,INF}),y(n,{INF,INF}),tag(n){}
 // Positive x makes each primary tie final. Drain each y tie to convergence
 // (including zero-y arcs) before advancing the secondary queue.
 void setup(const Graph&r,int t,const vector<int>& sources,Bound* keep, Bound* update=nullptr){
  for(int v:used)x[v]=y[v]={INF,INF},tag[v]=0;
  used.clear();
  int left=0;for(int v:sources)if(!tag[v]){tag[v]=1;++left;}
  Q q; x[t]={0,0};q.put(0,t);used.push_back(t);
  auto run=[&](bool primary,I limit){
   auto& d=primary?x:y;
   while(q.pending){
    I k=q.next();if(k>limit)break;
    auto &bin=q.bin[0];
    while(!bin.empty()){
     int u=bin.back().v;bin.pop_back();--q.pending;
     auto c=d[u];if((primary?c.x:c.y)!=k)continue;
     if(primary&&tag[u]){--left;tag[u]=0;}
     meter.reverse+=r[u].size();for(auto e:r[u]){
      auto &p=d[e.v];Cost z{c.x+e.x,c.y+e.y};
      if(primary?z<p:tie(z.y,z.x)<tie(p.y,p.x)){
       if(x[e.v].x==INF&&y[e.v].x==INF)used.push_back(e.v);
       if(primary?p.x!=z.x:(p.y!=z.y||z.y==k))q.put(primary?z.x:z.y,e.v);
       p=z;
      }
     }
    }
    if(primary&&limit==INF&&!left)break;
   }
  };
  run(true,INF);I B=0,R=0;
  for(int u:sources){tag[u]=0;if(x[u].x<INF)B=max(B,x[u].y);}
  Q saved=move(q);q=Q{};q.put(0,t);y[t]={0,0};run(false,B);
  for(int u:sources)if(x[u].x<INF){assert(y[u].y<=B);R=max(R,y[u].x);}
  q=move(saved);run(true,R);
  if(update){
   // Newly settled distances clipped to the fallback cutoffs are globally
   // consistent. Max with old bounds, then clip at the original cutoffs.
   // Absent vertices already equal those cutoffs and cannot change.
   for(auto& c:update->a){
    I dx=min(update->rx,max(c.x,min(x[c.v].x,R)));
    I dy=min(update->by,max(c.y,min(y[c.v].y,B)));
    meter.raised+=dx>c.x||dy>c.y;
    c.x=dx;c.y=dy;
   }
   meter.visited+=update->a.size();
  }
  if(!keep)return;
  keep->rx=R;keep->by=B;
  size_t count=0;for(int v:used)count+=x[v].x<R||y[v].y<B;
  size_t m=1;while(m<count)m*=2;
  keep->a.reserve(count);keep->buckets.assign(m,-1);
  for(int v:used)if(x[v].x<R||y[v].y<B){keep->put(v,min(x[v].x,R),min(y[v].y,B));keep->volume+=r[v].size();}
 }
 Front fresh(const Snapshot& f,int s,int t){
  if(x[s].x==INF)return {};
  auto ans=settleEarly?freshControl<true>(0,f.g,f.r,s,t,x,y,{},FULL,INF,true)
                         :freshControl<false>(0,f.g,f.r,s,t,x,y,{},FULL,INF,true);
  meter.scans+=ans.exp;meter.edges+=ans.arcs;
  return move(ans.paths);
 }
};
// Repair needs only scalar bounds. All new witnesses end at actual goals.
// A consistent old lower bound stays consistent on every deletion subgraph.
Out mend(const Snapshot& f,int s,int t,const Bound& h,const Front& old,I limit,I rx=INF,I by=INF){
 Out out;Gap gaps;bool bad=false;I top=INF;
 I xmax=INF,ymax=INF;int runs=0;
 // Outer uses two scalars. Outer+D additionally tests the surviving staircase
 // inside the box, with the same O(1) test when only one run failed.
 if(policy==3||policy==4){
  for(auto &[c,path]:old){
   if(!check(path,c,f.g,s,t)){
    if(!bad){if(!runs)ymax=top; ++runs;xmax=INF;}
    bad=true;continue;
   }
   if(bad)xmax=c.first;
   bad=false;top=c.second;out.paths.emplace(c,path);
  }
  if(!runs)return out;
 }else{
 for(auto& [c,path]:old){
  if(!check(path,c,f.g,s,t)){bad=true;continue;}
  if(!policy)continue;
  if(policy==1||bad)gaps.corners.emplace_back(c.first,top);
  top=c.second;bad=false;out.paths.emplace(c,path);
 }
 if(policy==1||bad)gaps.corners.emplace_back(INF,top);
 if(gaps.corners.empty())return out;
 }
 I beta=INF;for(auto e:f.r[t])beta=min(beta,I(e.y));
 struct State{I best=INF;int pred=-1;bool active=false;Cost lb{-1,-1};};
 struct Page{State a[64];};
 vector<unique_ptr<Page>> pages((f.g.size()+63)/64);
 auto at=[&](int v)->State&{
  auto &p=pages[v>>6];if(!p)p=make_unique<Page>();
  auto &c=p->a[v&63];if(c.lb.x<0){c.lb=h.get(v);c.lb.x=min(c.lb.x,rx);c.lb.y=min(c.lb.y,by);if(v!=t)c.lb.y=max(beta,c.lb.y);}
  return c;
 };
 vector<Step> trace;Pending q;I cap=INF;
 q.add({at(s).lb.x,0,s,-1});
 vector<int> heap;
 auto cmp=[&](int i,int j){return at(i).lb.x<at(j).lb.x;};
 while(q.count){
  auto &bin=q.next(3,[&](const Label& l){auto &u=at(l.v);return l.c<u.best&&l.c+u.lb.y<cap;});
  I k=q.last;
  if(policy==3||policy==4){
   if(k>=xmax)break;
   cap=min(cap,ymax);
   if(policy==4&&runs>1){
    auto it=out.paths.upper_bound({k,INF});
    if(it!=out.paths.begin())cap=min(cap,prev(it)->first.second);
   }
  }else cap=min(cap,gaps.cap(k));
  if(cap<=0)break;
  auto offer=[&](int v,I c,int pred){
   auto &b=at(v);if(c>=b.best||c+b.lb.y>=cap)return;
   b.best=c;b.pred=pred;
   if(!b.active){b.active=true;heap.push_back(v);push_heap(heap.begin(),heap.end(),cmp);}
  };
  for(auto l:bin)offer(l.v,l.c,l.parent);
  bin.clear();
  while(!heap.empty()){
   pop_heap(heap.begin(),heap.end(),cmp);int u=heap.back();heap.pop_back();
   auto &b=at(u);b.active=false;
   if(u==t){
    Path p{t};for(int j=b.pred;j>=0;j=trace[j].parent)p.push_back(trace[j].v);
    reverse(p.begin(),p.end());out.paths.emplace(Pair{k,b.best},move(p));cap=b.best;continue;
   }
   if(out.arcs+I(f.g[u].size())>limit){out.restarted=1;return out;}
   if(recorder)recorder->emplace_back(u,k-b.lb.x,b.best);
   int pred=trace.size();trace.push_back({u,b.pred});++out.exp;out.arcs+=f.g[u].size();
   for(auto e:f.g[u]){
    auto &v=at(e.v);I c=b.best+e.y;if(c>=v.best||c+v.lb.y>=cap)continue;
    I j=k-b.lb.x+e.x+v.lb.x;assert(j>=k);
    if(j==k)offer(e.v,c,pred);else q.add({j,c,e.v,pred});
   }
  }
 }
 // Pure outer can rediscover a cost dominated by an interior survivor.
 if(policy==3&&runs>1){
  I best=INF;for(auto it=out.paths.begin();it!=out.paths.end();){
   if(it->first.second>=best)it=out.paths.erase(it);
   else{best=it->first.second;++it;}
  }
 }
 return out;
}
// Postings list each query once per distinct witness edge. Only lost/gained
// dependencies are removed/inserted. Intervals are derived from the old front.
struct Inverse {
 unordered_map<Key,vector<int>> ix;
 vector<vector<Key>> keys;
 explicit Inverse(int n):keys(n){}
 void replace(int i,const Front& F){
  vector<Key> now;
  for(auto& [c,p]:F)for(size_t k=1;k<p.size();++k)now.push_back(edgeKey(p[k-1],p[k]));
  sort(now.begin(),now.end());now.erase(unique(now.begin(),now.end()),now.end());
  auto &old=keys[i];size_t a=0,b=0;
  while(a<old.size()||b<now.size()){
   if(b==now.size()||(a<old.size()&&old[a]<now[b])){
    auto it=ix.find(old[a++]);if(bulk&&it==ix.end())continue;assert(it!=ix.end());auto &w=it->second;
    auto p=find(w.begin(),w.end(),i);assert(p!=w.end());*p=w.back();w.pop_back();if(w.empty())ix.erase(it);
   }else if(a==old.size()||now[b]<old[a])ix[now[b++]].push_back(i);
   else ++a,++b;
  }
  old=move(now);
 }
};
#include "projection.hpp"
vector<Costs>* targetFront;
ofstream paired;
struct Engine{
 vector<unique_ptr<RepairSpace>> replay;
 mt19937 rngFixed{912453};
 void compare(const Snapshot& f,int i,I allowance){
  int s=od[i].first,t=od[i].second;
  auto &old=F[i];auto &h=H[group[i]];
  auto [cx,cy]=clips[i];
  const string names[]={"d","a","b","o","xonly","yonly","nox","noy","defer","nofloor","idorder","clip"};
  const int rules[]={4,0,1,3,7,8,5,6,4,4,4,4};
  if(replay.empty())for(int j=0;j<12;j++)replay.emplace_back(new RepairSpace);
  int runs=0;bool last=false;for(auto &[cost,path]:old){
   bool bad=!check(path,cost,f.g,s,t);runs+=bad&&!last;last=bad;
  }
  assert(runs);
  vector<int> order(12);iota(order.begin(),order.end(),0);shuffle(order.begin(),order.end(),rngFixed);
  I arcs[12]={},scans[12]={};int stopped[12]={};vector<I> dt[12];
  for(int pass=-1;pass<12;pass++){
   rotate(order.begin(),order.begin()+1,order.end());
   for(int j:order){
    disableFloor=j==9;changeOrder=j==10;
    auto &w=*replay[j];I rx=j==11?cx:INF,by=j==11?cy:INF;
    I tick=ns();
    Out z=(j==8?fastRepair<1>(w,f,s,t,h,old,allowance,rx,by,rules[j])
                :fastRepair<2>(w,f,s,t,h,old,allowance,rx,by,rules[j]));
    I dur=ns()-tick;
    if(pass<0){
     if(!z.restarted)assert(valid(z.paths,(*targetFront)[i],f,s,t));
     arcs[j]=z.arcs;scans[j]=z.exp;stopped[j]=z.restarted;
    }else{
     assert(arcs[j]==z.arcs&&scans[j]==z.exp&&stopped[j]==z.restarted);
     dt[j].push_back(dur);
    }
   }
  }
  disableFloor=changeOrder=false;
  assert(scans[8]==scans[0] && arcs[8]==arcs[0] && stopped[8]==stopped[0]);
  for(int j=0;j<12;j++){
   sort(dt[j].begin(),dt[j].end());
   paired<<epoch-1<<','<<i<<','<<runs<<','<<allowance<<','<<names[j]<<','<<scans[j]<<','<<arcs[j]<<','<<stopped[j]<<','<<(dt[j][5]+dt[j][6])/2.0<<'\n';
  }
 }

 RepairSpace ws;
 int speed=3;
 Out repair(const Snapshot& f,int s,int t,const Bound& h,const Front& old,I limit,I rx=INF,I by=INF){
  if(speed==1)return fastRepair<0>(ws,f,s,t,h,old,limit,rx,by,policy);
  if(speed==2)return fastRepair<1>(ws,f,s,t,h,old,limit,rx,by,policy);
  if(speed==3)return fastRepair<2>(ws,f,s,t,h,old,limit,rx,by,policy);
  return mend(f,s,t,h,old,limit,rx,by);
 }

 const Pairs& od;string mode;int n;
 bool index,privateBounds,rebuild,pooled;
 vector<Front> F;vector<int> group;vector<Bound> H;
 Inverse inv;Scratch scratch;vector<int> marked;
 vector<Pair> clips;
 vector<int> live;
 vector<Front> extremes;
 vector<I> l2lim;
 int epoch=0,stops=0,sweeps=0;I scans=0;
 Engine(const Snapshot&f,const Pairs& pairs,string name):
 od(pairs),mode(name),n(pairs.size()),index(mode!="scan"&&mode!="rescan"&&mode!="broadcast"),
 privateBounds(mode=="private"||mode=="single"),rebuild(mode=="rebuild"||mode=="gl"||mode=="glo"||mode=="ro"||mode=="rp"),
 pooled(mode=="clip"||mode=="audit"||mode=="bounded"||mode=="broadcast"||mode=="single"),F(n),group(n),inv(n),scratch(f.g.size()),marked(n){
  if(mode=="gl"||mode=="glo")l2lim.assign(f.g.size(),INF);
  map<int,int> ids;
  for(int i=0;i<n;i++)group[i]=privateBounds?i:ids.emplace(od[i].second,int(ids.size())).first->second;
  H.resize(privateBounds?n:ids.size());clips.resize(n);extremes.resize(n);if(groupProbe)live.resize(H.size());
 }
 // The frontier is the reverse-reachable set only when the queue drains.
 // A partial traversal cannot invalidate a query. Tags are always restored.
 void excludeGroup(const Snapshot& f,int t,const vector<int>& ids){
  ++meter.probes;
  auto &tag=scratch.tag;
  int queue[maxProbe+1],end=1,head=0,work=0;
  assert(!tag[t]);tag[t]=1;queue[0]=t;
  while(head<end){
   const auto& edges=f.r[queue[head]];
   if(edges.size()>size_t(maxProbe-work))break;
   ++head;work+=edges.size();
   for(const auto& e:edges)if(!tag[e.v]){
    tag[e.v]=1;queue[end++]=e.v;
   }
  }
  meter.probeEdges+=work;
  if(head==end){
   ++meter.complete;
   for(int i:ids)if(!tag[od[i].first]){F[i].clear();++meter.excluded;}
  }
  for(int j=0;j<end;++j)tag[queue[j]]=0;
 }
 // Use scratch tags between sweeps. Once a pair is disconnected monotone
 // deletions can never make it feasible again.
 bool reachable(const Snapshot& f,int s,int t){
  if(s==t)return true;
  auto &seen=scratch.tag;
  vector<int> a{s},b{t},used{s,t};seen[s]=1;seen[t]=2;bool ok=false;
  while(!a.empty()&&!b.empty()&&!ok){
   bool forward=a.size()<=b.size();
   auto &v=forward?a:b;auto &g=forward?f.g:f.r;
   vector<int> next;
   for(int u:v)for(auto e:g[u]){
    if(!seen[e.v]){seen[e.v]=seen[u];used.push_back(e.v);next.push_back(e.v);}
    else if(seen[e.v]!=seen[u])ok=true;
   }
   next.swap(v);
  }
  for(int v:used)seen[v]=0;
  return ok;
 }
 vector<int> step(const Snapshot& f,bool init){
  ++epoch;vector<int> dirty;
  if(init){dirty.resize(n);iota(dirty.begin(),dirty.end(),0);}
  else if(index){
   for(auto [u,v]:f.delta){
    auto it=inv.ix.find(edgeKey(u,v));if(it==inv.ix.end())continue;
    for(int i:it->second)if(marked[i]!=epoch)dirty.push_back(i),marked[i]=epoch;
    if(bulk){meter.freed+=it->second.size();inv.ix.erase(it);}
   }
  }else for(int i=0;i<n;i++)if(!alive(F[i],f,od[i]))dirty.push_back(i);
  map<int,vector<int>> todo;
  for(int i:dirty)todo[group[i]].push_back(i);
  for(auto& [g,ids]:todo){
   int t=od[ids.front()].second;++meter.groups;
   auto solve=[&](const vector<int>& rows,bool save){
    vector<int> sources;for(int i:rows)sources.push_back(od[i].first);
    scratch.setup(f.r,t,sources,save?&H[g]:nullptr,refresh&&!init&&!rebuild?&H[g]:nullptr);++sweeps;
    for(int i:rows){
     int s=od[i].first;
     if(mode=="gl"||mode=="glo"){
      F[i]=runL2(f,s,t,scratch.x,scratch.y,F[i],!init&&mode=="glo",&l2lim);
     }else if(!init&&(mode=="ro"||mode=="rp")){
      if(scratch.x[s].x==INF){F[i].clear();continue;}
      Mask mask(f,s,t,F[i],mode=="rp");
      auto z=maskedTCS(mask,mode=="rp",0,f.g,f.r,s,t,scratch.x,scratch.y,{},FULL,INF,true);
      meter.scans+=z.exp;meter.edges+=z.arcs;
      F[i]=mask.merge(move(z.paths));
     }else F[i]=scratch.fresh(f,s,t);
    }
   };
   if(init||rebuild){
    solve(ids,init&&!rebuild);
    if(init&&!rebuild)for(int i:ids)if(!F[i].empty()){
     clips[i]={F[i].rbegin()->first.first,F[i].begin()->first.second};
     if(mode=="audit"){extremes[i].insert(*F[i].begin());extremes[i].insert(*F[i].rbegin());}
    }
   }
   else{
    vector<int> retry;
    // Without a witness, a dead source can force the fallback reverse
    // sweep to exhaust a large graph. Only test immediately before retry.
    auto queueRetry=[&](int i,bool hasPath){
     if(groupProbe && !hasPath){
      int s=od[i].first;
      ++meter.late;
      if(!reachable(f,s,t)){
       ++meter.unreachable;F[i].clear();return;
      }
     }
     retry.push_back(i);
    };
    bool gate=any_of(f.delta.begin(),f.delta.end(),[&](Arc e){return e.second==t;});
    // One reverse pass over the stored region is the proxy for one rebuild.
    // All unfinished pairs for this target can share a single fresh sweep.
    I limit=min(truncateRegion?H[g].volume:INF,f.m/(gate?divisor:2*divisor)),remaining=limit;
    if(pooled)sort(ids.begin(),ids.end());
    if(shuffleSeed&&ids.size()>1){
     mt19937 rng(unsigned(shuffleSeed)*2654435761u+unsigned(t)*2246822519u+epoch);
     shuffle(ids.begin(),ids.end(),rng);
    }
    if(groupProbe && ids.size()>1 && int(ids.size())==live[g] && !f.r[t].empty())
     excludeGroup(f,t,ids);
    for(int i:ids){
     if(groupProbe && F[i].empty())continue;
     int s=od[i].first;
     if(f.g[s].empty()||f.r[t].empty()){F[i].clear();continue;}
     if(!pooling)remaining=limit;
     if(connectivity){
      bool witness=false;
      for(auto& [cost,path]:F[i])if(check(path,cost,f.g,s,t)){witness=true;break;}
      if(!witness){++meter.probes;if(!reachable(f,s,t)){F[i].clear();++meter.excluded;continue;}}
     }
     if(remaining==0){
      bool witness=false;
      if(groupProbe)for(auto& [cost,path]:F[i])
       if(check(path,cost,f.g,s,t)){witness=true;break;}
      queueRetry(i,witness);continue;
     }
     auto [rx,by]=mode=="clip"?clips[i]:Pair{INF,INF};
     compare(f,i,remaining);
     auto z=repair(f,s,t,H[g],F[i],pooled?remaining:f.m/(gate?2:4),rx,by);scans+=z.exp;
     meter.scans+=z.exp;meter.edges+=z.arcs;
     if(z.restarted){++meter.restarts;meter.discard+=z.arcs;}
     if(pooled)remaining=z.restarted?0:remaining-z.arcs;
     if(z.restarted){
      // A nonempty partial front contains only validated survivors or
      // actual goal paths recovered in this batch.
      queueRetry(i,!z.paths.empty());++stops;
     }else F[i]=move(z.paths);
    }
    meter.retry+=retry.size();if(!retry.empty())solve(retry,false);
   }
   if(index||groupProbe)for(int i:ids){
    if(groupProbe)live[g]+=init?int(!F[i].empty()):-int(F[i].empty());
    if(index)inv.replace(i,F[i]);
   }
  }
  return dirty;
 }
};
