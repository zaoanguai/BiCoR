#include<bits/stdc++.h>
#include<zlib.h>
using namespace std;
struct Dimacs{
 gzFile f; char buf[256]; int n,m;
 Dimacs(const char* p) {
  f=gzopen(p,"rb");assert(f);gzbuffer(f,1<<20);
  do{assert(gzgets(f,buf,sizeof buf));}while(buf[0]=='c');
  assert(sscanf(buf,"p sp %d %d",&n,&m)==2);
 }
 void next(int &a,int &b,int &c){
  do{assert(gzgets(f,buf,sizeof buf));}while(buf[0]=='c');
  assert(buf[0]=='a');
  char* p=buf+1;a=strtol(p,&p,10);b=strtol(p,&p,10);c=strtol(p,&p,10);
  assert(a>0&&a<=n&&b>0&&b<=n&&c>=0);
 }
 void finish(){
  while(gzgets(f,buf,sizeof buf))assert(buf[0]=='c'||buf[0]=='\n');
  assert(gzeof(f));assert(gzclose(f)==Z_OK);
 }
};
int main(int argc,char** argv){
 ios::sync_with_stdio(false);cin.tie(nullptr);assert(argc==4);
 Dimacs x(argv[1]),y(argv[2]);
 int n=x.n,m=x.m;
 assert(y.n==n&&y.m==m);
 string name=argv[3];assert((name=="USA"&&n==23947347&&m==58333344)||(name=="CTR"&&n==14081816&&m==34292496));
 cerr<<name<<" vertices="<<n<<" raw_arcs="<<m<<endl;
 cout<<n<<" "<<m<<'\n';
 int xx=INT_MAX,yy=xx,loops=0;vector<uint64_t> edges;edges.reserve(m);
 for(int i=0;i<m;i++){
  int a,b,d,c,e,t;x.next(a,b,d);y.next(c,e,t);assert(a==c&&b==e);
  if(a!=b){
   xx=min(xx,d);yy=min(yy,t);
   edges.emplace_back((uint64_t(a)<<32)|unsigned(b));
  }else loops++;
  cout<<a<<" "<<b<<" "<<d<<" "<<t<<"\n";
 }
 x.finish();y.finish();cout.flush();assert(cout);assert(xx>0);
 sort(edges.begin(),edges.end());edges.erase(unique(edges.begin(),edges.end()),edges.end());
 cerr<<"min distance="<<xx<<" min time="<<yy<<" loops="<<loops<<" simple arcs="<<edges.size()<<endl;
 assert(edges.size()==(name=="USA"?57708624u:33866826u));
 cerr<<"All distance and time endpoints aligned"<<endl;
}
