#pragma once
// Every threshold describes [previous right, right).  Only the first
// interval is needed in the common single-run case.  Keep it inline.
struct Thresholds {
 Pair first;
 vector<Pair> tail;
 size_t cursor=0;
 bool cleanup=false;
 void append(I right,I cap,int count){
  if(!count) first={right,cap};
  else tail.emplace_back(right,cap);
 }
 bool advance(I x){
  while(x>=first.first){
   if(cursor==tail.size())return false;
   first=tail[cursor++];
  }
  return true;
 }
 // Generated keys need not be ordered. This test cannot move the cursor.
 bool permits(I x,I y) const {
  if(x<first.first)return true; // current cap already checked
  if(cursor==tail.size() || x>=tail.back().first || y>=tail[cursor].second)return false;
  if(x<tail[cursor].first)return true;
  auto it=upper_bound(tail.begin()+cursor+1,tail.end(),Pair{x,INF});
  return it!=tail.end() && y<it->second;
 }
 bool build(const Snapshot& f,int s,int t,const Front& old,Front& survivors,int rule){
  tail.clear();cursor=0;cleanup=false;
  // A rebuilds the entire front; B seeds every surviving step.
  // Both share the queue, workspace and pre-enqueue test with C, O and D.
  if(rule<=1){
   int count=0; I top=INF; bool failed=false;
   for(const auto &[cost,path]:old){
    if(!check(path,cost,f.g,s,t)){failed=true;continue;}
    if(!rule)continue;
    append(cost.first,top,count++);top=cost.second;
    survivors.emplace_hint(survivors.end(),cost,path);
   }
   if(!rule&&!failed)return false;
   append(INF,top,count);
   return true;
  }
  bool lost=false;
  I top=INF,finalRight=INF;
  int runs=0;
  for(const auto &[c,path]:old){
   if(!check(path,c,f.g,s,t)){lost=true;continue;}
   if(lost){
    if(rule==2||runs==0)append(c.first,top,runs);
    else if(rule==3)first.first=c.first;
    finalRight=c.first;++runs;lost=false;
   }
   top=c.second;
   survivors.emplace_hint(survivors.end(),c,path);
  }
  if(lost){
   if(rule==2||runs==0)append(INF,top,runs);
   else if(rule==3)first.first=INF;
   finalRight=INF;++runs;
  }
  if(!runs)return false;
  // Omit just one envelope inequality. Without dominance, all
  // outputs are merged with surviving solutions and Pareto-filtered.
  if(rule==7||rule==8){
   first={rule==7?finalRight:INF,rule==8?first.second:INF};
   cleanup=true;return true;
  }
  if(rule==5) finalRight=INF;
  if(rule==6){
   I cap=INF;int count=0;
   for(const auto &[c,path]:survivors){
    if(c.first>=finalRight)break;
    append(c.first,cap,count++);cap=c.second;
   }
   append(finalRight,cap,count);return true;
  }
  if((runs==1&&rule!=5)||rule==2)return true;
  // Match the two envelope definitions using the same lookup kernel.
  const I right=finalRight;
  tail.clear();
  if(rule==3)cleanup=true;
  else{
   auto it=survivors.lower_bound({first.first,0});
   while(it!=survivors.end()&&it->first.first<right){
    I cap=it->first.second;++it;
    tail.emplace_back(it==survivors.end()?right:min(right,it->first.first),cap);
   }
  }
  return true;
 }
};

struct RepairSpace {
 struct State{
  I best; Cost lb;
  int pred;
  bool active;
  uint64_t stamp=0;
 };
 struct Page{State slots[64];};
 vector<Page*> directory;
 vector<int> touched;
 vector<unique_ptr<Page>> pool;
 uint64_t epoch=0;
 Pending queue;
 vector<int> heap;
 vector<Step> trace;
 Thresholds windows;
 void begin(size_t vertices){
  if(++epoch==0){pool.clear();epoch=1;}
  directory.resize((vertices+63)/64,nullptr);
 }
 void finish(){
  for(int i:touched)directory[i]=nullptr;
  touched.clear();
  // Bound retained capacity after a pathological search or an interruption.
  if(pool.size()>1024)pool.resize(1024);
  auto clear=[](auto &v,size_t keep){
   if(v.capacity()>keep)decay_t<decltype(v)>().swap(v);
   else v.clear();
  };
  for(auto& v:queue.b)clear(v,1024);
  queue.last=queue.count=0;clear(heap,2048);clear(trace,16384);
  clear(windows.tail,256);clear(touched,8192);
 }
 State& get(int v,const Bound& h,int t,I beta,I rx,I by){
  auto &page=directory[v>>6];
  if(!page){
   size_t i=touched.size();
   if(i==pool.size())pool.emplace_back(new Page);
   page=pool[i].get();touched.push_back(v>>6);
  }
  auto &a=page->slots[v&63];
  if(a.stamp!=epoch){
   a.stamp=epoch;a.active=false;a.best=INF;a.pred=-1;
   a.lb=h.get(v);a.lb.x=min(a.lb.x,rx);a.lb.y=min(a.lb.y,by);
   if(v!=t)a.lb.y=max(beta,a.lb.y);
  }
  return a;
 }
 State& live(int v){return directory[v>>6]->slots[v&63];}
};

// Variant 0 retains the binary lookup, 1 uses the monotone cursor,
// 2 also filters cross-contour labels before entering the radix queue.
template<int Variant>
Out fastRepair(RepairSpace& w,const Snapshot& f,int s,int t,const Bound& h,
               const Front& old,I limit,I rx,I by,int rule){
 Out out;
 Gap gaps;
 if constexpr(Variant==0){
  I top=INF;bool bad=false;
  for(const auto &[c,path]:old){
   if(!check(path,c,f.g,s,t)){bad=true;continue;}
   if(bad)gaps.corners.emplace_back(c.first,top);
   top=c.second;bad=false;out.paths.emplace_hint(out.paths.end(),c,path);
  }
  if(bad)gaps.corners.emplace_back(INF,top);
  if(gaps.corners.empty())return out;
 }else if(!w.windows.build(f,s,t,old,out.paths,rule))return out;
 w.begin(f.g.size());
 struct End{RepairSpace& w;~End(){w.finish();}} end{w};
 I beta=disableFloor?0:INF;if(!disableFloor)for(auto e:f.r[t])beta=min(beta,I(e.y));
 auto at=[&](int v)->RepairSpace::State&{return w.get(v,h,t,beta,rx,by);};
 auto &trace=w.trace;auto &q=w.queue;auto &heap=w.heap;
 I cap=INF;
 q.add({at(s).lb.x,0,s,-1});
 auto cmp=[&](int i,int j){
  if(changeOrder)return (i==t?-1:i)<(j==t?-1:j); // re-open on improvement, goal remains last
  return w.live(i).lb.x<w.live(j).lb.x;
 };
 while(q.count){
  auto &bin=q.next(1,[&](const Label& l){auto &u=w.live(l.v);return l.c<u.best&&l.c+u.lb.y<cap;});
  I k=q.last;
  if constexpr(Variant==0)cap=min(cap,gaps.cap(k));
  else{
   if(!w.windows.advance(k))break;
   cap=min(cap,w.windows.first.second);
  }
  if(cap<=0)break;
  auto offer=[&](RepairSpace::State& b,int v,I c,int pred){
   b.best=c;b.pred=pred;
   if(!b.active){b.active=true;heap.push_back(v);push_heap(heap.begin(),heap.end(),cmp);}
  };
  for(auto l:bin){
   auto &b=w.live(l.v);
   if(l.c<b.best&&l.c+b.lb.y<cap)offer(b,l.v,l.c,l.parent);
  }
  bin.clear();
  while(!heap.empty()){
   pop_heap(heap.begin(),heap.end(),cmp);int u=heap.back();heap.pop_back();
   auto &b=w.live(u);b.active=false;
   if(u==t){
    Path p{t};for(int j=b.pred;j>=0;j=trace[j].parent)p.push_back(trace[j].v);
    reverse(p.begin(),p.end());out.paths.emplace(Pair{k,b.best},move(p));cap=b.best;continue;
   }
   if(out.arcs+I(f.g[u].size())>limit){out.restarted=1;return out;}
   if(recorder)recorder->emplace_back(u,k-b.lb.x,b.best);
   int pred=trace.size();trace.push_back({u,b.pred});++out.exp;out.arcs+=f.g[u].size();
   for(auto e:f.g[u]){
    auto &v=at(e.v);I c=b.best+e.y;
    if(c>=v.best||c+v.lb.y>=cap)continue;
    I j=k-b.lb.x+e.x+v.lb.x;assert(j>=k);
    if(j==k)offer(v,e.v,c,pred);
    else{
     if constexpr(Variant==2)if(!w.windows.permits(j,c+v.lb.y))continue;
     q.add({j,c,e.v,pred});
    }
   }
  }
 }
 if(w.windows.cleanup){
  I best=INF;
  for(auto it=out.paths.begin();it!=out.paths.end();){
   if(it->first.second>=best)it=out.paths.erase(it);
   else{best=it->first.second;++it;}
  }
 }
 return out;
}
