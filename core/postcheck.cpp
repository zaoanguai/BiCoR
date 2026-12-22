#include "base.hpp"
#include "postings.hpp"
// Model check hot lists, partial losses, equal-cost replacements and filter collisions.
int main(){
 mt19937 gen(7319);
 constexpr int n=32768;
 Inverse inv(n);
 vector<int> ids(n),mark(n),dirty;
 iota(ids.begin(),ids.end(),0);
 Key a=edgeKey(1,2),b=edgeKey(2,3);
 int k=4;while(Inverse::bit(edgeKey(2,k))!=Inverse::bit(a))++k;
 Key d=edgeKey(2,k);
 Front f{{{1,2},{1,2,3}},{{2,1},{1,2,k}}};
 Front g{{{1,2},{1,2,3}}};
 for(int i:ids)inv.replace(i,f);
 assert(inv.ix.size()==3 && inv.ix.at(a).size()==n && inv.slots.size()==3);
 shuffle(ids.begin(),ids.end(),gen);
 for(int i=0;i<n-5;++i) inv.replace(ids[i],g);
 assert(inv.ix.at(d).size()==5&&!inv.slots.count(d));
 for(int i:ids)inv.replace(i,f);
 assert(inv.take(a,1,mark,dirty)==n && dirty.size()==n);
 assert(inv.take(a,1,mark,dirty)==0 && inv.take(d,1,mark,dirty)==n && dirty.size()==n);
 assert(inv.ix.size()==1&&inv.slots.size()==1);
 Front h{{{1,2},{4,2,3}}};
 for(int i:ids)inv.replace(i,h);
 assert(inv.ix.size()==2 && inv.ix.at(b).size()==n);
 shuffle(ids.begin(),ids.end(),gen);
 for(int i:ids)inv.replace(i,Front{});
 assert(inv.ix.empty()&&inv.slots.empty());
 cout<<"hot "<<n<<" colliding_bits 1 duplicate_routes 0\n";
 const int m=768;
 Inverse v(m);vector<Front> active(m);
 for(int batch=1;batch<=500;++batch){
  for(int j=0;j<200;++j){
   int i=gen()%m,u=1+gen()%24,w=100+gen()%80;
   active[i]=Front{{{1,2},{u,50,w}},{{2,1},{u,50,w+1}}};
   v.replace(i,active[i]);
  }
  map<Key,set<int>> truth;
  for(int i=0;i<m;i++)for(auto& [c,p]:active[i])
   for(size_t j=1;j<p.size();++j)truth[edgeKey(p[j-1],p[j])].insert(i);
  assert(truth.size()==v.ix.size());
  for(auto& [e,w]:v.ix){
   assert(w.size()==truth.at(e).size() && set<int>(w.begin(),w.end())==truth.at(e));
   if(w.size()<=8)assert(!v.slots.count(e));
   else for(size_t j=0;j<w.size();++j)assert(v.slots.at(e).at(w[j])==j);
  }
  set<int> expected;dirty.clear();
  for(Key e:{edgeKey(1+gen()%24,50),edgeKey(50,100+gen()%80)}){
   expected.insert(truth[e].begin(),truth[e].end());
   v.take(e,batch+1,mark,dirty);
  }
  assert(dirty.size()==expected.size()&&set<int>(dirty.begin(),dirty.end())==expected);
  for(int i:dirty)v.replace(i,active[i]=Front{});
 }
 cout<<"random batches 500 replacements 100000 exact membership and routing\n";
}
