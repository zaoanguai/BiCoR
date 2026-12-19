// Fixed-source, fixed-goal, backward MOPBD*, Ren et al. RA-L 2022, Algorithms 2-5.
// A label's cost is from u to t. h[u] lower-bounds the cost from s to u.
// G is all live labels, V is its settled subset. No approximate dominance.
struct PathPlanner {
 struct State {
  Pair c;
  int u,parent,head=-1,prev=-1,next=-1;
  bool live=true,settled=false;
 };
 struct Top {
  Pair f;int id;
  bool operator<(const Top&x)const{return tie(f,id)>tie(x.f,x.id);}
 };
 vector<Pair> h;
 vector<vector<int>> labels;
 vector<State> tree;
 vector<Top> open;
 int s,t;bool restorePending; bool batch=false;
 long long expansions=0,removed=0;
 void push(int u,Pair c,int parent){
  int i=tree.size();tree.push_back({c,u,parent});
  if(parent>=0){
   auto &p=tree[parent];
   tree[i].next=p.head;
   if(p.head>=0)tree[p.head].prev=i;
   p.head=i;
  }
  labels[u].push_back(i);
  open.push_back({plusC(h[u],c),i});
  push_heap(open.begin(),open.end());
 }
 bool dominated(int u,Pair c,bool settledOnly)const{
  for(int i:labels[u])if((!settledOnly||tree[i].settled)&&leq(tree[i].c,c))return true;
  return false;
 }
 void erase(int i,vector<int>&dirty){
  auto &a=tree[i];if(!a.live)return;
  while(a.head>=0)erase(a.head,dirty);
  if(a.prev>=0)tree[a.prev].next=a.next;
  else if(a.parent>=0)tree[a.parent].head=a.next;
  if(a.next>=0)tree[a.next].prev=a.prev;
  auto &v=labels[a.u];auto it=find(v.begin(),v.end(),i);assert(it!=v.end());*it=v.back();v.pop_back();
  if(a.settled||restorePending)dirty.push_back(a.u);
  a.live=false;removed++;
 }
 void regenerate(const Graph&g,vector<int>&dirty){
  if(dirty.empty())return;
  sort(dirty.begin(),dirty.end());dirty.erase(unique(dirty.begin(),dirty.end()),dirty.end());
  vector<pair<Pair,int>> cand;
  for(int u:dirty){
   if(u==t)continue;
   cand.clear();
   for(auto e:g[u])for(int i:labels[e.v])if(tree[i].settled){
    auto c=extend(tree[i].c,e);
    if(!dominated(u,c,false))cand.push_back({c,i});
   }
   sort(cand.begin(),cand.end());I best=INF;
   for(auto [c,p]:cand)if(c.second<best){push(u,c,p);best=c.second;}
  }
  dirty.clear();
 }
 void init(const Graph&g,int a,int b,bool extra,bool exact){
  s=a;t=b;restorePending=extra;labels.resize(g.size());
  h=heuristic(g,s,t,exact);push(t,{0,0},-1);
 }
 void process(const Graph&g,const vector<Arc>&changes){
  // Algorithm 5 per directed arc on the updated graph. The extra variant batches the dirty set.
  vector<int> roots,dirty;
  for(auto [u,v]:changes){
   for(int i:labels[u]){
   int p=tree[i].parent;if(p>=0&&tree[p].u==v)roots.push_back(i);
   }
   for(int i:roots)erase(i,dirty);
   roots.clear();
   if(!batch)regenerate(g,dirty);
  }
  regenerate(g,dirty);
 }
 Front compute(const Graph&g,const Graph&r){
  vector<Top> later;
  vector<int> dirty,kill;
  while(!open.empty()){
   pop_heap(open.begin(),open.end());auto [f,i]=open.back();open.pop_back();
   if(!tree[i].live)continue;
   int u=tree[i].u;Pair c=tree[i].c;
   if(dominated(s,f,true)){later.push_back({f,i});continue;}
   if(dominated(u,c,true)){erase(i,dirty);dirty.clear();continue;}
   kill.clear();
   for(int j:labels[u])if(tree[j].settled&&leq(c,tree[j].c))kill.push_back(j);
   for(int j:kill)erase(j,dirty);
   assert(tree[i].live);tree[i].settled=true;expansions++;
   regenerate(g,dirty);
   for(auto e:r[u]){
    Pair y=extend(c,e);
    if(!dominated(e.v,y,false))push(e.v,y,i);
   }
  }
  open.swap(later);make_heap(open.begin(),open.end());
  Front z;
  for(int i:labels[s])if(tree[i].settled){
   auto &p=z[tree[i].c];
   for(int j=i;j!=-1;j=tree[j].parent){assert(tree[j].live);p.push_back(tree[j].u);}
  }
  return z;
 }
};
