template<bool settle> Out freshControl(I floorY,const Graph&g,const Graph&r,int s,int t,const vector<Cost>&d,const vector<Cost>&l,const Front&old,Mode mode,I budget,bool initial=false,bool suspend=false,int flags=0,I renew=0,I ceiling=INF){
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
 if(mode==FULL)save({R,0,s,-1},Y[s].y,true);
 Pending q;
 if(X[s].x<R)q.add({X[s].x,0,s,-1});
 vector<int> heap;
 auto cmp=[&](int i,int j){return X[i].x<X[j].x;};
 while(q.count){
  auto& bin=q.next(flags,[&](const Label& z){
   return z.c<access(z.v).value&&z.c+lb(z.v)<cap;
  });I k=q.last;cap=min(cap,windows.cap(k));
  if(cap<=0)break;
  if(mode==FULL && settle){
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
    assert(!settle||mode!=FULL);save({k,c,v,access(v).pred},c);cap=c;if(renew)budget=min(ceiling,out.arcs+renew);continue;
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
