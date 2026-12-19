#ifndef AGENTHELPERS_H
#define AGENTHELPERS_H
#include "AgentNode.h"
#include <iostream>
#include <unordered_set>
using namespace std;

/* Type Aliases */

using AgentPtrSet = std::unordered_set<AgentNode*, AgentPtrHash, AgentPtrEqual>;

/* Function Declarations for Set Helpers */

bool is_disjoint(AgentPtrSet set1, AgentPtrSet set2);

AgentPtrSet& union_rep1(AgentPtrSet& set1, AgentPtrSet set2);


/* 
Definitions, 
following the declarations 
for template classes in header files 
*/


bool is_disjoint(AgentPtrSet set1, AgentPtrSet set2)
{
  bool disjoint = true;
  for(const auto& y : set2){
    if(set1.count(y)==1){
      disjoint = false;
    }
  }
  for(const auto& x : set1){
    if(set2.count(x)==1){
      disjoint = false;
    }
  }
  return disjoint;
};


AgentPtrSet& union_rep1(AgentPtrSet& set1, AgentPtrSet set2)
{
  set1.insert(set2.begin(),set2.end());
  return set1;
};



#endif // AGENTHELPERS_H