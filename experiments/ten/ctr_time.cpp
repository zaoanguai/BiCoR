#include<bits/stdc++.h>
#include<zlib.h>
using namespace std;
const int C=14081816,U=23947347;
using P=pair<uint64_t,int>;
vector<P> coords(string g,int n){
 vector<P> v;v.reserve(n);gzFile f=gzopen(("inputs/USA-road-d."+g+".co.gz").c_str(),"rb");assert(f);gzbuffer(f,1<<20);char b[256];
 while(gzgets(f,b,sizeof b)){
  if(b[0]!='v')continue;
  char *p=b+1;int i=strtol(p,&p,10),x=strtol(p,&p,10),y=strtol(p,&p,10);
  assert(i>0&&i<=n&&x<0&&y>0);
  v.emplace_back((uint64_t(unsigned(x))<<32)|unsigned(y),i);
 }
 assert(gzeof(f)&&gzclose(f)==Z_OK&&int(v.size())==n);sort(v.begin(),v.end());
 int d=0;for(int i=1;i<n;i++)d+=v[i-1].first==v[i].first;
 cerr<<g<<" "<<n<<" vertices with "<<d<<" repeated coordinates"<<endl;return v;
}
int main(){
 ios::sync_with_stdio(false);cin.tie(nullptr);
 auto a=coords("CTR",C),b=coords("USA",U);
 vector<int> toUSA(C+1);int p=0;
 for(auto [k,i]:a){
  while(p<U&&b[p].first<k)p++;
  assert(p<U&&b[p].first==k);
  toUSA[i]=b[p++].second;
 }
 cerr<<"coordinate match complete"<<endl;
 ifstream us("data/USA-road-d.txt");int n,m; us>>n>>m;assert(us&&n==U&&m==58333344);
 struct Edge {int v,d,t;};
 vector<vector<Edge>> out(U+1);
 for(int i=0;i<m;i++){int x,y,d,t;us>>x>>y>>d>>t;assert(us);out[x].push_back({y,d,t});}
 gzFile f=gzopen("inputs/USA-road-d.CTR.gr.gz","rb");assert(f);gzbuffer(f,1<<20);char buf[256];long long count=0,ambig=0;
 while(gzgets(f,buf,sizeof buf)){
  if(buf[0]!='a'){
   string row(buf);auto pos=row.find("road-d.CTR");if(pos!=string::npos)row[pos+5]='t';cout<<row;continue;
  }
  char *q=buf+1;int i=strtol(q,&q,10),j=strtol(q,&q,10),d=strtol(q,&q,10);
  int x=toUSA.at(i),y=toUSA.at(j);
  auto &v=out[x];auto it=find_if(v.begin(),v.end(),[&](auto e){return e.v==y&&e.d==d;});
  if(it==v.end()){cerr<<"absent "<<i<<" "<<j<<" "<<x<<" "<<y<<" "<<d<<" at "<<count<<endl;return 2;}
  for(auto e:v)if(e.v==y&&e.d==d&&e.t!=it->t)ambig++;
  cout<<"a "<<i<<" "<<j<<" "<<it->t<<'\n';v.erase(it);count++;
 }
 assert(gzeof(f)&&gzclose(f)==Z_OK&&count==34292496);cout.flush();assert(cout);cerr<<count<<" matched, differing times for other identical arcs: "<<ambig<<endl;
}
