#include "base.hpp"
// Independent label enumeration in actual cost order, using Oracle only for endpoints.
// Save one representative to avoid redundant verification solves after irrelevant deletions.
Front exact(const Snapshot&f,int s,int t,Oracle& a){
 auto [fast,R]=a.endpoint(f.r,s,t,true,INF);
 if(fast==INF)return {};
 auto [len,B]=a.endpoint(f.r,s,t,false,R);
 for(int v:a.seen)a.y[v]=INF;
 a.seen.clear();Front out;vector<Step> trail;
 using L=tuple<I,I,int,int>;priority_queue<L,vector<L>,greater<L>> q;
 q.emplace(0,0,s,-1);
 while(!q.empty()){
  auto [x,y,u,p]=q.top();q.pop();
  if(a.y[u]<=y||a.y[t]<=y)continue;
  if(a.y[u]==INF)a.seen.push_back(u);
  a.y[u]=y;
  if(u==t){
   Path r{t};for(;p>=0;p=trail[p].parent)r.push_back(trail[p].v);
   reverse(r.begin(),r.end());assert(check(r,{x,y},f.g,s,t));out[{x,y}]=move(r);
   if(y==fast)break;
   continue;
  }
  int id=trail.size();trail.push_back({u,p});
  for(auto e:f.g[u])if(x+e.x+a.d[e.v].first<=R&&y+e.y<=B&&y+e.y<min(a.y[e.v],a.y[t]))
    q.emplace(x+e.x,y+e.y,e.v,id);
 }
 assert(!out.empty()&&out.begin()->first==Pair(len,B)&&out.rbegin()->first==Pair(R,fast));
 return out;
}
Pairs draw(const Snapshot& f,int count,int dest,int low,mt19937& rng){
 Pairs od;set<int> targets;int n=f.g.size()-1;
 vector<vector<int>> src;vector<int> ts;vector<int> d(n+1,-1);
 for(int tries=0;(int)ts.size()<dest;tries++){
  assert(tries<dest*100);
  int t=1+rng()%n;if(!targets.insert(t).second)continue;
  vector<int> q{t},pool;d[t]=0;
  for(int i=0;i<(int)q.size();i++){
   int u=q[i];if(d[u]>=low)pool.push_back(u);
   if(d[u]==low+32)continue;
   for(auto e:f.r[u])if(d[e.v]<0)d[e.v]=d[u]+1,q.push_back(e.v);
  }
  for(int v:q)d[v]=-1;
  if((int)pool.size()<(count+dest-1)/dest)continue;
  shuffle(pool.begin(),pool.end(),rng);
  pool.resize((count+dest-1)/dest);src.push_back(move(pool));ts.push_back(t);
 }
 for(int i=0;i<count;i++)od.emplace_back(src[i%dest][i/dest],ts[i%dest]);
 return od;
}
int main(int argc,char**argv){
 assert(argc==10);ios::sync_with_stdio(false);cin.tie(nullptr);
 string tag=argv[1];int N=stoi(argv[2]),T=stoi(argv[3]),K=stoi(argv[4]),bp=stoi(argv[5]),low=stoi(argv[6]),target=stoi(argv[7]),seed=stoi(argv[8]);
 Snapshot f;road(f,tag);int n=f.g.size()-1;I m=f.m;
 mt19937 rng(34639+n+stoi(argv[9])*457),er(98731+m+seed*157),tr(5236+seed);
 auto od=draw(f,N,T,low,rng);Oracle ref(n+1);vector<Front> F(N);
 Pairs edges;edges.reserve(m);
 for(int u=1;u<=n;u++)for(auto e:f.g[u])edges.emplace_back(u,e.v);
 shuffle(edges.begin(),edges.end(),er);
 cout<<tag<<" "<<N<<" "<<K<<" "<<n<<" "<<m<<"\n";
 for(auto [s,t]:od)cout<<s<<" "<<t<<"\n";
 int j=0;set<Arc> injected;
 for(int z=0;z<=K;z++){
  f.delta.clear();
  // Greedily cover a target number of reference queries. Prefer the
  // most widely shared surviving edge, then the edge closest to t.
  if(target<0 && z){
   map<Arc,set<int>> cover;
   map<Arc,int> near;
   for(int i=0;i<N;i++)for(auto &[c,p]:F[i])for(int k=1;k<int(p.size());k++){
    Arc e{p[k-1],p[k]};cover[e].insert(i);
    int d=p.size()-k;
    if(!near.count(e)||near[e]>d)near[e]=d;
   }
   int left=(-target*N+50)/100;
   set<int> got;
   while(left>0){
    Arc take;int best=0,dist=INT_MAX;
    for(auto&[e,ids]:cover){
     int gain=0;for(int i:ids)gain+=!got.count(i);
     if(gain>left||!gain)continue;
     if(gain>best||(gain==best&&near[e]<dist))take=e,best=gain,dist=near[e];
    }
    if(!best)break;
    f.remove(take.first,take.second);left-=best;
    for(int i:cover.at(take))got.insert(i);
   }
   cerr<<"target "<<z<<" "<<got.size()<<" "<<f.delta.size()<<endl;
  }
  if(target>0&&z&&z%target==0){
   auto &b=F[tr()%N];if(!b.empty()){
    auto &p=next(b.begin(),tr()%b.size())->second;int k=1+tr()%(p.size()-1);
    f.remove(p[k-1],p[k]);injected.emplace(p[k-1],p[k]);
   }
  }
  while(m-f.m<m*bp*z/(10000LL*K)){
   auto e=edges.at(j++);if(!injected.count(e))f.remove(e.first,e.second);
  }
  cout<<f.delta.size()<<"\n";for(auto [u,v]:f.delta)cout<<u<<" "<<v<<"\n";
  vector<int> diff;
  for(int i=0;i<N;i++)if(!z||!alive(F[i],f,od[i])){
   auto [s,t]=od[i];auto p=exact(f,s,t,ref);
   if(!z||costs(p)!=costs(F[i]))diff.push_back(i);
   F[i]=move(p);
  }
  cout<<diff.size()<<"\n";
  for(int i:diff){cout<<i<<" "<<F[i].size();for(auto &[c,p]:F[i])cout<<" "<<c.first<<" "<<c.second;cout<<"\n";}
  if(z%10==0)cerr<<z<<" "<<m-f.m<<" "<<ns()/1e9<<endl;
 }
}
