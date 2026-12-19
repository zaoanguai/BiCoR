// Each run contributes a corner. Outer only needs the first top and last right boundary.
struct Mask{
 I rx=INF,by=INF; Gap gap;
 Front kept;
 Mask()=default;
 Mask(const Snapshot& f,int s,int t,const Front& old,bool project){
  bool any=false,inside=false;I top=INF;
  for(const auto& row:old){
   if(!check(row.second,row.first,f.g,s,t)){
    if(!any)by=top;
    any=inside=true;rx=INF;
   }else{
    if(inside){rx=row.first.first;if(project)gap.corners.emplace_back(rx,top);}
    top=row.first.second;inside=false;kept.insert(row);
   }
  }
  if(inside&&project)gap.corners.emplace_back(INF,top);
  assert(any);
 }
 Front merge(Front other){
  kept.merge(other); // Prefer the surviving witness on exact ties.
  I y=INF;
  for(auto p=kept.begin();p!=kept.end();){
   if(p->first.second>=y)p=kept.erase(p);
   else {y=p->first.second;++p;}
  }
  return move(kept);
 }
};
#include "kernels.inc"
Front runL2(const Snapshot& f,int s,int t,const vector<Cost>&x,const vector<Cost>&y,const Front& old,bool outer,vector<I>* reusable){
 if(x[s].x==INF)return {};
 Mask mask;
 if(outer)mask=Mask(f,s,t,old,false);
 auto a=freshL2::search<LEX2,true>(mask.rx,mask.by,reusable,f.g,s,t,x,y,true);
 meter.scans+=a.scans;
 Front out;
 for(size_t i=0;i<a.costs.size();i++)out.emplace(a.costs[i],move(a.paths[i]));
 if(outer)return mask.merge(move(out));
 return out;
}
// Same gating, reverse sweeps and original dense LEX2 array in both per-query runs.
bool stepL2(Trial& j,const Snapshot& f,bool init,bool outer){
 auto s=j.s,t=j.t;
 if(!init){
  if(!j.connected(f)){bool changed=!j.F.empty();j.F.clear();return changed;}
  if(s!=t&&(f.g[s].empty()||f.r[t].empty())){bool changed=!j.F.empty();j.F.clear();return changed;}
  if(alive(j.F,f,{s,t}))return false;
 }
 ++meter.groups;
 auto [x,y]=freshL2::prep(f.r,s,t,true);
 j.F=runL2(f,s,t,x,y,j.F,!init&&outer,nullptr);
 return true;
}
