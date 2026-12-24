#ifndef AGENTTREECLASS_H
#define AGENTTREECLASS_H
#include "AgentNode.h"
#include "AgentHelpers.h"
#include <unordered_map>
#include <vector>

using namespace std;

using PtrSetVector = std::vector<AgentPtrSet>;


struct AncestorSaver
{
  AgentNode** lineage;
  size_t gen_counter;
};


class AgentTreeClass
{
  private:
    std::unordered_map<AgentNode*, AgentPtrSet, AgentPtrHash> tree;
    AgentPtrSet family;
    AgentNode* root;
    AgentPtrSet empty;
    
  public:
    AgentTreeClass(AgentNode* n1);
    AgentPtrSet& get_full_family();
    void tree_print() const;
    const AgentPtrSet& get_ch(AgentNode* n) const;
    bool is_parent(AgentNode* n) const;
    void insert_parent(AgentNode* new_parent);
    void insert_child(AgentNode* parent, AgentNode* baby);
    void abort_child(AgentNode* parent, AgentNode* baby);
    void abort_parent(AgentNode* parent);
    bool is_tree_still();
    int tree_search(AgentNode* lost_node);
    PtrSetVector foliate_to(AgentNode* lost_node);
    AncestorSaver get_ancestry(AgentNode* lost_node);
    std::vector<AgentNode*> get_ancestry_vector(AgentNode* lost_node);
    void rotate_to(AgentNode* lost_node);
};



AgentTreeClass::AgentTreeClass(AgentNode* n1)
{
  empty = {};
  root = n1;
  family = { root };
  tree[root] = {}; /* by definition, trees are nonempty and have one parent! */
};



AgentPtrSet& AgentTreeClass::get_full_family()
{
  for(const auto& kv : tree){
    const AgentPtrSet& v = kv.second;
    family.insert(kv.first);
    family.insert(v.begin(),v.end());
  }
  return family;
};



void AgentTreeClass::tree_print() const
{
  for(const auto& kv : tree){
    cout << "Parent node:" << endl;
    kv.first -> node_print();
    cout << "\n";
    cout << "Children of Parent:" << endl;
    for(const auto& n : kv.second){
      n -> node_print();
      cout << "\n";
    }
  }
};


const AgentPtrSet& AgentTreeClass::get_ch(AgentNode* n) const
{
  auto it = tree.find(n);
  if( it == tree.end() ){
    return empty;
  }
  else{
    return it->second;
  }
};



bool AgentTreeClass::is_parent(AgentNode* n) const
{
  bool is_parent = false;
  auto it = tree.find(n);
  if( it == tree.end() ){
    return is_parent;
  }
  return !is_parent; 
}



void AgentTreeClass::insert_parent(AgentNode* new_parent)
{
  family.insert(new_parent);
  tree[new_parent] = {};
};



void AgentTreeClass::insert_child(AgentNode* parent, AgentNode* baby)
{
  family.insert(baby);
  AgentPtrSet& children = tree[parent];
  children.insert(baby);
};



void AgentTreeClass::abort_child(AgentNode* parent, AgentNode* baby)
{
  tree[parent].erase(baby);
};



void AgentTreeClass::abort_parent(AgentNode* parent)
{
  if( parent != root ){
    family.erase(parent);
    tree.erase(parent);
  }
  else {
    cout << "sorry, can't abort parent; she's the root!" << endl;
  } 
};




bool AgentTreeClass::is_tree_still()
{
  bool is_tree = true;
  AgentPtrSet  nodes_accounted_for = { root };

  for(const auto& p : tree){
    for(const auto& q : tree){
      const AgentNode* p_k=p.first;
      const AgentNode* q_k=q.first;
      if( (p_k != q_k) && !is_disjoint(p.second,q.second) ){
        cout << "oh no, my child sets overlap!" << endl;
        is_tree = false;
      }
    }
  }

  for(const auto& kv : tree){
    const AgentPtrSet& kids = kv.second;
    union_rep1(nodes_accounted_for, kids);
  }

  if(nodes_accounted_for != family){
    cout << "oh no, there are nodes in the family which are unaccounted for!" << endl;
    is_tree = false;
  }
  return is_tree;
}



int AgentTreeClass::tree_search(AgentNode* lost_node)
{
  AgentPtrSet current_depth = { root };
  size_t j = 0;
  while(j< family.size()){
    AgentPtrSet next_depth = {};
    if( current_depth.find(lost_node) != current_depth.end() ){
      cout << "We found the node we sought, with ( ";
      lost_node -> node_print();
      cout << " ) at depth " << j << endl;
      return j;
    }
    else{
      for(const auto& n : current_depth){
        union_rep1(next_depth, get_ch(n));
      }
    }
    current_depth = next_depth;
    j+=1;
  }
  return -1;
}


/*
12.06.2026 fixed by Claude
*/

PtrSetVector AgentTreeClass::foliate_to(AgentNode* lost_node)
{
  PtrSetVector levels;
  levels.reserve( tree.size() );

  AgentPtrSet current = { root };
  bool found = false;

  while( !current.empty() ){
    if( current.find(lost_node) != current.end() ){
      found = true;
      break;
    }
    levels.push_back(current);
    AgentPtrSet next;
    for(AgentNode* n : current){
      union_rep1(next, get_ch(n));
    }
    current = std::move(next);
  }

  if( !found ){
    levels.clear();
  }
  levels.shrink_to_fit();     // release the unused reserved slots
  return levels;
}


/*
12.06.2026 fixed by Claude
*/

AncestorSaver AgentTreeClass::get_ancestry(AgentNode* lost_node)
{
  const PtrSetVector levels = foliate_to(lost_node);

  if( lost_node != root && levels.empty() ){
    return AncestorSaver{ nullptr, 0 };
  }

  size_t cap = levels.size() + 1;
  AgentNode** lineage = new AgentNode*[cap]();      // () zero-initializes
  size_t anc_count = 0;
  lineage[0] = lost_node;

  for(auto dset = levels.rbegin(); dset != levels.rend(); ++dset){
    for(AgentNode* x : *dset){
      if( get_ch(x).count(lineage[anc_count]) ){
        lineage[++anc_count] = x;
        break;
      }
    }
  }
  return AncestorSaver{ lineage, anc_count + 1 };
}




// same lineage as get_ancestry, [lost_node, parent, ..., root], but in a
// std::vector; frees the raw array that get_ancestry allocates.
// An empty vector means lost_node was not found.
std::vector<AgentNode*> AgentTreeClass::get_ancestry_vector(AgentNode* lost_node)
{
  AncestorSaver ancestry = get_ancestry(lost_node);
  std::vector<AgentNode*> lineage;
  if( ancestry.lineage != nullptr ){
    lineage.assign(ancestry.lineage, ancestry.lineage + ancestry.gen_counter);
    delete[] ancestry.lineage;
  }
  return lineage;
}



void AgentTreeClass::rotate_to(AgentNode* lost_node)
{
  /*if( family.find(lost_node)!=family.end() ){
    cout << "lost_node is not in the family of nodes! \n";
    return;
  }*/
  if( !is_parent(lost_node) ){
    insert_parent(lost_node);
  }
  AncestorSaver ancestry = get_ancestry(lost_node);
  AgentNode**& lineage = ancestry.lineage;
  for(size_t j=0; j+1<ancestry.gen_counter; j++){
    cout << "changing the parent of " << endl;
    lineage[j+1] -> node_print();
    cout << endl;
    abort_child(lineage[j+1],lineage[j]);
    insert_child(lineage[j],lineage[j+1]);
  }
  delete[] ancestry.lineage;
  cout << "assigning the new root node! \n" << endl;
  root = lost_node;
}


#endif // AGENTTREECLASS_H

/*  Remember, if you instantiate a variable
of type variant, and the value happens to be an int (for example), 
the type of that variable is STILL 'variant' with the given options.
If you check whether its type is int, the answer is no!

*/

/*
slightly broken, removed by Taf 12.6
template <class T>
PtrSetVector<T> AgentTreeClass::foliate_to(AgentNode* lost_node)
{
  PtrSetVector<T>* tree_foliation = new PtrSetVector<T>();
  
  size_t fam_size = family.size();
  tree_foliation -> reserve( fam_size );
  
  AgentPtrSet current_depth = { root };
  int j = 0;
  
  while( j < fam_size ){
    AgentPtrSet next_depth = {};
    if( current_depth.find(lost_node) != current_depth.end() ){
      cout << "foliation between root and ( ";
      lost_node -> node_print(); 
      cout << " ) formed :)" << endl;
      break;
    }
    else{
      for(const auto& n : current_depth){
        union_rep1(next_depth, get_ch(n)); //unclear how this will respond to heap allocation, union_rep1 may need edits
      }
      tree_foliation -> push_back(next_depth); 
    }
    current_depth = std::move(next_depth);
    j+=1;
  }
  return *tree_foliation;
}
*/

/*
slightly broken, removed by Taf 12.6
template <class T>
AncestorSaver<T> AgentTreeClass::get_ancestry(AgentNode* lost_node)
{
  cout << "beginning of ancestry collection function" << endl;
  PtrSetVector<T> tree_foliation = foliate_to(lost_node);
  
  size_t lineage_size = tree_foliation.size()+1;
  AgentNode** lineage = new AgentNode*[lineage_size];
  
  AncestorSaver<T> ancestry = AncestorSaver<T>{lineage,lineage_size};
  
  int anc_count = 0;
  ancestry.lineage[anc_count] = lost_node;
  
  for(typename std::vector<AgentPtrSet>::reverse_iterator dset = tree_foliation.rbegin(); dset != tree_foliation.rend(); ++dset){
    cout << "iterating through the foliation backwards.." << endl;
    AgentPtrSet real_set = *dset;
    cout << "dereferenced dset!" << endl;
    for( auto x = real_set.begin(); x != real_set.end(); x++ ){
      assert( anc_count+1 < ancestry.gen_counter );
      cout << "now iterating through the level sets in the foliation" << endl;
      const AgentPtrSet& kids = get_ch(*x);
      if( kids.find(ancestry.lineage[anc_count]) != kids.end() ){
        anc_count+=1;
        ancestry.lineage[anc_count] = *x;
        break;
      }
    }
  }
  
  
  return ancestry;  
  
}
*/
