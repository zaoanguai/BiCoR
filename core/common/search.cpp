#include <bits/stdc++.h>
using namespace std;
using I=long long;
const I INF=1LL<<60;
struct Cost{I x,y;};
bool operator<(Cost a,Cost b){return tie(a.x,a.y)<tie(b.x,b.y);}
Cost operator+(Cost a,Cost b){return {a.x+b.x,a.y+b.y};}
I dot(Cost a,Cost b){return a.x*b.x+a.y*b.y;}
struct Edge{int v,x,y;};
using Graph=vector<vector<Edge>>;
struct Item{
 I x,y; int v;
 bool operator<(Item b)const{return tie(x,y,v)>tie(b.x,b.y,b.v);}
};
using Queue=priority_queue<Item>;
vector<Cost> reverseSSSP(const Graph& r,int goal,Cost w){
 vector<Cost> d(r.size(),{INF,INF});
 d[goal]={0,0};Queue q;q.push({0,0,goal});
 while(!q.empty()){
  auto [x,y,v]=q.top();q.pop();
  if(y!=(w.x?d[v].y:d[v].x)||x!=dot(w,d[v])) continue;
  for(auto e:r[v]){
   Cost p=d[v]+Cost{e.x,e.y},o=d[e.v];
   I a=dot(w,p),b=w.x?p.y:p.x;
   if(o.x==INF||a<dot(w,o)||(a==dot(w,o)&&b<(w.x?o.y:o.x))){
    d[e.v]=p;q.push({a,b,e.v});
   }
  }
 }
 return d;
}
vector<Cost> frontier(vector<Cost> p){
 sort(p.begin(),p.end()); vector<Cost> z;
 for(auto a:p)if(z.empty()||a.y<z.back().y)z.push_back(a);
 return z;
}
struct Normal{Cost w;vector<I> h;};
double ms(){return 1000.*clock()/CLOCKS_PER_SEC;}
template<bool feasible,bool bypass>
void run2(const Graph& g,int s,int t,const string& method,double start,double common,
          const vector<Cost>& X,const vector<Cost>& Y) {
 vector<Cost> sol={Y[s]};
 vector<I> closed(g.size(),INF);
 I upper=INF, pushes=1,exp=0,peak=1,local=0,pops=0;
 Queue q;
 vector<Item> stack;
 auto bias=[&](int v){return feasible?X[v].y-Y[v].y:0LL;};
 q.push({X[s].x,Y[s].y+bias(s),s});
 while(!q.empty()||!stack.empty()){
  Item a;
  if(!stack.empty()){a=stack.back();stack.pop_back();}
  else {a=q.top();q.pop();}
  auto [x,z,v]=a;
  ++pops;
  I y=z-bias(v);
  if(y>=closed[v]||y>=upper||x>=Y[s].x)continue;
  closed[v]=y;
  I gy=y-Y[v].y, gx=x-X[v].x;
  I u=gy+X[v].y;
  if(u<upper){upper=u;sol.push_back({x,u});}
  if(y>=upper) continue;
  ++exp;
  for(auto e:g[v]){
   int j=e.v;
   if(Y[j].y==INF)continue;
   I b=gy+e.y+Y[j].y;
   if(b>=closed[j]||b>=upper)continue;
   I c=gx+e.x+X[j].x;
   if(c>=Y[s].x)continue;
   I d=b+bias(j);
   if(bypass && c==x&&d==z){stack.push_back({c,d,j});++local;}
   else{q.push({c,d,j});++pushes;}
  }
  peak=max<I>(peak,q.size()+stack.size());
 }
 auto f=frontier(sol);
 double end=ms();
 cout<<method<<' '<<common-start<<" 0 "<<end-common<<' '<<end-start<<' '<<exp<<' '<<pushes<<' '<<peak<<' '<<pops<<' '<<local<<" 0 2 "<<f.size();
 for(auto a:f)cout<<' '<<a.x<<','<<a.y;
 cout<<endl;
}
// Each outer bucket holds a primary contour. No secondary ordering across buckets.
struct Rec{
 I y; int v;
 bool operator<(Rec b)const{return tie(y,v)>tie(b.y,b.v);}
};
template<int mode>
void contour(const Graph& g,int s,int t,const string& method,double start,double common,
             const vector<Cost>& X,const vector<Cost>& Y){
 const I lo=X[s].x, hi=Y[s].x;
 vector<Cost> sol={Y[s]};
 vector<I> closed(g.size(),INF);
 I upper=INF, pushes=0,exp=0,peak=0,live=0,local=0,pops=0,phases=0;
 vector<vector<Rec>> bins(hi-lo);
 auto bias=[&](int v){return (mode==2||mode==3)?X[v].y-Y[v].y:0LL;};
 if(hi>lo){bins[0].push_back({Y[s].y+bias(s),s});pushes=live=peak=1;}
 vector<Rec> stack;
 vector<int> stamp;
 vector<vector<int>> level;
 if(mode>=4&&mode<=6)stamp.assign(g.size(),-1);
 if((mode==4||mode==6) && hi<=8192)level.resize(hi+1);
 vector<vector<Rec>> rawlevel;
 bool direct=mode==8&&hi<=8192;
 if(direct)rawlevel.resize(hi+1);
 vector<int> heap;
 auto cmp=[&](int a,int b){return X[a].x<X[b].x;};
 for(I x=lo;x<hi;x++){
  auto &bin=bins[x-lo];
  if(bin.empty())continue;
  ++phases;
  size_t head=0;
  I top=-1;
  auto offer=[&](int v,I y){
    if(y>=upper||y>=closed[v])return;
    closed[v]=y;
    if(stamp[v]==x-lo)return;
    stamp[v]=x-lo;
    if((mode==4||mode==6) && hi<=8192){
     I h=X[v].x;level[h].push_back(v);top=max(top,h);
    }else{heap.push_back(v);push_heap(heap.begin(),heap.end(),cmp);}
    ++local;++live;
  };
  if(mode>=4&&mode<=6){
   I best=upper;
   if(mode!=6)for(auto [y,v]:bin)best=min(best,y+X[v].y-Y[v].y);
   if(best<upper){upper=best;sol.push_back({x,upper});}
   for(auto [y,v]:bin){--live;offer(v,y);}
   bin.clear();
  }else if(mode==8){
   I best=upper;
   for(auto [y,v]:bin)best=min(best,y+X[v].y-Y[v].y);
   if(best<upper){upper=best;sol.push_back({x,upper});}
   if(direct){
    for(auto a:bin){I h=X[a.v].x;rawlevel[h].push_back(a);top=max(top,h);}
    bin.clear();
   }else make_heap(bin.begin(),bin.end(),[&](Rec a,Rec b){return cmp(a.v,b.v);});
  }else if(mode!=0&&mode!=7)make_heap(bin.begin(),bin.end());
  while(true){
   int v;I y,z=0;
   if(mode>=4&&mode<=6){
    if((mode==4||mode==6) && hi<=8192){
     while(top>=0&&level[top].empty())--top;
     if(top<0)break;
     v=level[top].back();level[top].pop_back();
    }else{
     if(heap.empty())break;
     pop_heap(heap.begin(),heap.end(),cmp);v=heap.back();heap.pop_back();
    }
    y=closed[v];--live;++pops;
    if(mode==6){
     I u=y-Y[v].y+X[v].y;
     if(u<upper){upper=u;sol.push_back({x,u});}
     if(y>=upper)continue;
    }
   }else{
    Rec a;
    if(!stack.empty()){a=stack.back();stack.pop_back();}
    else if(direct){
     while(top>=0&&rawlevel[top].empty())--top;
     if(top<0)break;
     a=rawlevel[top].back();rawlevel[top].pop_back();
    }else if(mode==7){
     if(head>=bin.size())break;
     a=bin[head++];
    }else{
     if(bin.empty())break;
     if(mode==8)pop_heap(bin.begin(),bin.end(),[&](Rec a,Rec b){return cmp(a.v,b.v);});
     else if(mode!=0)pop_heap(bin.begin(),bin.end());
     a=bin.back();bin.pop_back();
    }
    --live;++pops;
    v=a.v;z=a.y;y=z-bias(v);
    if(y>=closed[v]||y>=upper)continue;
    closed[v]=y;
    I u=y-Y[v].y+X[v].y;
    if(mode!=8&&u<upper){upper=u;sol.push_back({x,u});}
    if(y>=upper)continue;
   }
   ++exp;
   I gx=x-X[v].x,gy=y-Y[v].y;
   for(auto e:g[v]){
    int j=e.v;
    if(Y[j].y==INF)continue;
    I b=gy+e.y+Y[j].y;
    if(b>=closed[j]||b>=upper)continue;
    I c=gx+e.x+X[j].x;
    if(c>=hi)continue;
    I d=b+bias(j);
    if(c==x&&mode>=4&&mode<=6)offer(j,b);
    else{
     ++live;
     if(mode==3&&c==x&&z==d){stack.push_back({d,j});++local;}
     else{
      ++pushes;
      if(direct&&c==x){rawlevel[X[j].x].push_back({d,j});continue;}
      auto& dst=bins[c-lo];dst.push_back({d,j});
      if(mode==8&&c==x)push_heap(bin.begin(),bin.end(),[&](Rec a,Rec b){return cmp(a.v,b.v);});
      else if(mode!=0&&mode!=7&&c==x)push_heap(bin.begin(),bin.end());
     }
    }
   }
   peak=max(peak,live);
  }
  vector<Rec>().swap(bin);
 }
 auto f=frontier(sol);double end=ms();
 cout<<method<<' '<<common-start<<" 0 "<<end-common<<' '<<end-start<<' '<<exp<<' '<<pushes<<' '<<peak<<' '<<pops<<' '<<local<<' '<<phases<<" 2 "<<f.size();
 for(auto a:f)cout<<' '<<a.x<<','<<a.y;
 cout<<endl;
}
void solve(const Graph& g,const Graph& r,int s,int t,string method){
 double start=ms();
 auto X=reverseSSSP(r,t,{1,0}),Y=reverseSSSP(r,t,{0,1});
 if(X[s].x==INF){cout<<"unreachable\n";return;}
 double common=ms();
 if(method=="std")return run2<false,false>(g,s,t,method,start,common,X,Y);
 if(method=="lex")return run2<true,false>(g,s,t,method,start,common,X,Y);
 if(method=="same")return run2<false,true>(g,s,t,method,start,common,X,Y);
 if(method=="jump")return run2<true,true>(g,s,t,method,start,common,X,Y);
 if(method=="lifo")return contour<0>(g,s,t,method,start,common,X,Y);
 if(method=="bucket")return contour<1>(g,s,t,method,start,common,X,Y);
 if(method=="cbucket")return contour<2>(g,s,t,method,start,common,X,Y);
 if(method=="cstack")return contour<3>(g,s,t,method,start,common,X,Y);
 if(method=="topo")return contour<4>(g,s,t,method,start,common,X,Y);
 if(method=="theap")return contour<5>(g,s,t,method,start,common,X,Y);
 if(method=="late")return contour<6>(g,s,t,method,start,common,X,Y);
 if(method=="fifo")return contour<7>(g,s,t,method,start,common,X,Y);
 if(method=="rawtop")return contour<8>(g,s,t,method,start,common,X,Y);
 bool base=method=="boa";
 int k=(base||method=="early")?0:method.back()-'0';
 string how=method.substr(0,method.size()-1);
 vector<Cost> seed={X[s],Y[s]};
 vector<Normal> N;
 // Largest rectangle first, ties by x.
 using Pair=pair<Cost,Cost>;vector<Pair> pairs={{X[s],Y[s]}};
 auto area=[](Pair a){return (a.second.x-a.first.x)*(a.first.y-a.second.y);};
 while((int)N.size()<k&&!pairs.empty()){
  auto i=max_element(pairs.begin(),pairs.end(),[&](Pair a,Pair b){return area(a)<area(b);});
  auto [l,h]=*i;pairs.erase(i); if(h.x==l.x)break;
  I a=l.y-h.y,b=h.x-l.x,d=gcd(a,b);Cost w{a/d,b/d};
  auto z=reverseSSSP(r,t,w);Cost p=z[s];
  vector<I> hval(g.size());
  for(size_t v=0;v<g.size();v++)if(z[v].x<INF)hval[v]=dot(z[v],w);
  N.push_back({w,move(hval)});
  if(p.x>l.x&&p.x<h.x){
    seed.push_back(p);pairs.push_back({l,p});pairs.push_back({p,h});
  }
 }
 seed=frontier(seed);
 double pre=ms();
 vector<Cost> sol=base?vector<Cost>{}:seed;
 I upper=INF,push=1,expand=0,peak=1,cut=0,calls=0;
 vector<I> closed(g.size(),INF);
 Queue q;q.push({X[s].x,Y[s].y,s});
 size_t left=0;
 while(!q.empty()){
  auto [x,y,v]=q.top();q.pop();
  if(y>=closed[v]||y>=upper)continue;
  Cost g0{x-X[v].x,y-Y[v].y};
  closed[v]=y;
  if(base){
   if(v==t){upper=y;sol.push_back({x,y});continue;}
  }else{
   while(left<seed.size()&&seed[left].x<=x){upper=min(upper,seed[left].y);++left;}
   I u=g0.y+X[v].y;
   if(u<upper){upper=u;sol.push_back({x,u});}
   if(y>=upper)continue;
   if(!N.empty()&&how!="seed"){
    ++calls;
    size_t right=seed.size()-1;
    while(right>left&&seed[right-1].y<=y)--right;
    auto valid=[&](I A,I B){
     for(auto &m:N)if(dot(m.w,{A-g0.x,B-g0.y})<m.h[v])return false;
     return true;
    };
    bool ok=false;
    if(how=="box")ok=valid(seed[right].x-1,upper-1);
    else for(size_t i=left;i<=right;i++){
     I B=min(upper,seed[i-1].y)-1;
     if(valid(seed[i].x-1,B)){ok=true;break;}
    }
    if(!ok){++cut;continue;}
   }
  }
  expand++;
  for(auto e:g[v]){
   if(Y[e.v].y==INF)continue;
   I b=g0.y+e.y+Y[e.v].y;
   if(b>=closed[e.v]||b>=upper)continue;
   I a=g0.x+e.x+X[e.v].x;
   if(!base&&a>=seed.back().x)continue;
   q.push({a,b,e.v});++push;
  }
  peak=max<I>(peak,q.size());
 }
 auto f=frontier(sol);
 double end=ms();
 cout<<method<<' '<<common-start<<' '<<pre-common<<' '<<end-pre<<' '<<end-start<<' '<<expand<<' '<<push<<' '<<peak<<' '<<calls<<' '<<cut<<' '<<N.size()<<' '<<seed.size()<<' '<<f.size();
 for(auto a:f)cout<<' '<<a.x<<','<<a.y;
 cout<<endl;
}
int main(int argc,char**argv){
 ios::sync_with_stdio(false);cin.tie(nullptr);
 int n,m;cin>>n>>m;Graph g(n+1),r(n+1);
 for(int i=0;i<m;i++){
  int a,b,x,y;cin>>a>>b>>x>>y;
  assert(cin&&a>0&&a<=n&&b>0&&b<=n&&x>0&&y>0);
  g[a].push_back({b,x,y});r[b].push_back({a,x,y});
 }
 for(int i=3;i<argc;i++)solve(g,r,atoi(argv[1]),atoi(argv[2]),argv[i]);
 return 0;
}
