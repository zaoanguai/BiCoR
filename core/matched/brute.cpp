#include "../joint.hpp"
// Exhaustive simple paths, independent of both shortest-path kernels.
Costs brute(const Graph&g,int s,int t){
 vector<bool> used(g.size());set<Pair> out;
 function<void(int,I,I)> go=[&](int u,I x,I y){
  if(u==t){out.emplace(x,y);return;}
  used[u]=true;
  for(auto e:g[u])if(!used[e.v])go(e.v,x+e.x,y+e.y);
  used[u]=false;
 };
 go(s,0,0);Costs c;I best=INF;
 for(auto p:out)if(p.second<best)best=p.second,c.push_back(p);
 return c;
}
int main(){
 mt19937 gen(192173);
 I versions=0,checked=0,tests=0;
 // Exact checks at boundaries and after arbitrary forward jumps (incl. >64 runs).
 for(int i=0;i<2000;++i){
  Thresholds a;Gap b;
  I x=0,y=200000;int n=1+gen()%125;
  for(int j=0;j<n;++j){
   x+=1+gen()%20;y-=gen()%100+1;
   if(j==n-1&&i%2)x=INF;
   b.corners.emplace_back(x,y);a.append(x,y,j);
  }
  for(I k=0;k<2500;k+=gen()%90+1){
   auto cap=b.cap(k);assert(a.advance(k)==(cap>=0));if(cap<0)break;
   assert(a.first.second==cap);
   for(int j=0;j<25;++j){
    I z=k+gen()%2500;
    I secondary=j%2?cap-1:max(0LL,b.cap(z)-I(gen()%2));
    if(secondary>=cap)continue;
    assert(a.permits(z,secondary)==(secondary<b.cap(z)));++tests;
   }
  }
 }
 gen.seed(192173); // Reuse precisely the archived graph sequence after threshold fuzzing.
 for(int iter=0;iter<1000;iter++){
  int n=3+gen()%7;Snapshot f;f.g.resize(n+1);f.r.resize(n+1);Pairs del,od;
  for(int i=1;i<=n;i++)for(int j=1;j<=n;j++)if(i!=j){
   od.emplace_back(i,j);
   if(gen()%100<40){
    int x=1+gen()%4,y=iter%7?gen()%5:0;
    f.g[i].push_back({j,x,y});f.r[j].push_back({i,x,y});++f.m;del.emplace_back(i,j);
   }
  }
  shuffle(del.begin(),del.end(),gen);
  vector<unique_ptr<Engine>> engines;
  auto configure=[&](string mode){
   disableFloor=changeOrder=refresh=bulk=false;settleEarly=pooling=truncateRegion=connectivity=true;
   shuffleSeed=0;divisor=2;policy=4;
 int speed=3;
 // Connectivity is the delayed policy by default; p110 and eager are controls.
 bool eager=mode=="eager";
 connectivity=true;
 if(eager)mode="d";
 if(mode=="bounded")mode="c"; // the projection variant in the multirun study

 if(mode=="fast"||mode=="fo"||mode=="fd"||mode=="cache"||mode=="late"){
  speed=mode=="cache"?1:mode=="late"?2:3;
  policy=mode=="fo"?3:mode=="fd"?4:2;mode="bounded";
 }
 if(mode=="o")policy=3,mode="bounded";
 if(mode=="d")policy=4,mode="bounded";
 if(mode=="c")policy=2,mode="bounded";
 if(mode=="nox")policy=5,mode="bounded"; // survivor staircase, secondary cap only
 if(mode=="noy")policy=6,mode="bounded"; // survivor staircase, primary cap only
 if(mode=="xonly")policy=7,mode="bounded"; // no survivor staircase
 if(mode=="yonly")policy=8,mode="bounded";
 if(mode=="nofloor")disableFloor=true,mode="bounded";
 if(mode=="defer")speed=2,mode="bounded";
 if(mode=="idorder")changeOrder=true,mode="bounded";
 if(mode=="goal")settleEarly=false,mode="bounded";
 if(mode[0]=='g'&&isdigit(mode[1])){divisor=stoi(mode.substr(1));mode="bounded";}
 if(mode.size()==2&&mode[0]=='r'&&isdigit(mode[1])){shuffleSeed=stoi(mode.substr(1));mode="bounded";}
 if(mode=="a")policy=0,mode="bounded";
 if(mode=="b")policy=1,mode="bounded";
 if(mode=="refresh")refresh=true,mode="bounded";
 if(mode=="bulk")bulk=true,mode="bounded";
 if(mode.size()==4&&mode[0]=='p'){
  pooling=mode[1]=='1';truncateRegion=mode[2]=='1';connectivity=mode[3]=='1';mode="bounded";
 }
 groupProbe=connectivity&&!eager&&(mode=="bounded"||mode=="single"||mode=="broadcast"||mode=="clip");
 connectivity=eager;

   return make_pair(mode,speed);
  };
  vector<string> keys={"d","a","b","o","xonly","yonly","nox","noy","defer","goal","clip","nofloor","idorder","broadcast","single","rebuild","ro","rp","gl","glo","p011","p101","p110","eager","bounded","refresh","bulk","g1","g4","g8","r1","r2","r3","r4","r5"};
  for(auto &m:keys)engines.emplace_back(new Engine(f,od,configure(m).first));
  for(int z=0;;++z){
   f.delta.clear();
   if(z)for(int j=1+gen()%5;j>0&&!del.empty();--j){auto [u,v]=del.back();del.pop_back();f.remove(u,v);}
   vector<Costs> gold;
   for(auto [s,t]:od)gold.push_back(brute(f.g,s,t));
   versions+=gold.size();
   for(size_t j=0;j<keys.size();++j){
    auto &e=*engines[j];auto method=configure(keys[j]);e.speed=method.second;meter={};
    e.step(f,!z);
    if(groupProbe){
     vector<int> live(e.live.size());
     for(int i=0;i<e.n;++i)live[e.group[i]]+=!gold[i].empty();
     assert(live==e.live);
    }
    for(size_t i=0;i<od.size();++i){
     if(!valid(e.F[i],gold[i],f,od[i].first,od[i].second)){cerr<<"FAIL "<<iter<<" "<<z<<" "<<keys[j]<<" "<<i<<endl;return 2;}
     ++checked;
    }
   }
   if(del.empty())break;
  }
 }
 assert(versions==271182);
 cout<<"graphs 1000 versions "<<versions<<" comparisons "<<checked<<" threshold checks "<<tests<<endl;
}
