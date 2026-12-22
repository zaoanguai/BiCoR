#pragma once
// One posting per (edge, query), independent of the number of witnesses.
// The sketch is a negative filter. Stale bits add lookups, never missed hits.
struct Inverse {
 static constexpr size_t small=8;
 unordered_map<Key,vector<int>> ix;
 unordered_map<Key,unordered_map<int,size_t>> slots;
 vector<vector<Key>> keys;
 bitset<65536> seen;
 explicit Inverse(int n):keys(n){}
 static size_t bit(Key e){return (e*0x9e3779b97f4a7c15ULL)>>48;}
 void add(Key e,int i){
  seen.set(bit(e));
  auto &v=ix[e];
  if(v.size()==small){
   auto &p=slots[e];p.reserve(small*2);
   for(size_t j=0;j<small;++j)p.emplace(v[j],j);
   p.emplace(i,small);
  }else if(v.size()>small)slots.at(e).emplace(i,v.size());
  v.push_back(i);
 }
 void remove(Key e,int i){
  auto it=ix.find(e);
  if(it==ix.end())return; // deleted edges have already been routed and released
  auto &v=it->second;
  if(v.size()<=small){
   auto p=find(v.begin(),v.end(),i);assert(p!=v.end());*p=v.back();
  }else{
   auto &p=slots.at(e);
   auto j=p.at(i);assert(v[j]==i);
   v[j]=v.back();p.at(v[j])=j;p.erase(i);
   if(v.size()==small+1)slots.erase(e);
  }
  v.pop_back();if(v.empty())ix.erase(it);
 }
 size_t take(Key e,int epoch,vector<int>& marked,vector<int>& dirty){
  if(!seen.test(bit(e)))return 0;
  auto it=ix.find(e);if(it==ix.end())return 0;
  for(int i:it->second)if(marked[i]!=epoch)dirty.push_back(i),marked[i]=epoch;
  size_t n=it->second.size();
  if(n>small)slots.erase(e);
  ix.erase(it);return n;
 }
 void replace(int i,const Front& F){
  vector<Key> now;
  for(auto& [c,p]:F)for(size_t k=1;k<p.size();++k)now.push_back(edgeKey(p[k-1],p[k]));
  sort(now.begin(),now.end());now.erase(unique(now.begin(),now.end()),now.end());
  auto &old=keys[i];size_t a=0,b=0;
  while(a<old.size()||b<now.size()){
   if(b==now.size()||(a<old.size()&&old[a]<now[b]))remove(old[a++],i);
   else if(a==old.size()||now[b]<old[a])add(now[b++],i);
   else ++a,++b;
  }
  old=move(now);
 }
};
