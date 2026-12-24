#ifndef AGENTNODE_H
#define AGENTNODE_H
// #include "NodeHelpers.h"
#include "AgentNodeType.h"
#include <iostream>
#include <string>
#include <type_traits>
#include <cstddef>
#include <functional>


/*
12.17.2026 4:19pm
We want to alter the node definition,
by alterring hash, the corresponding hash for pointers,
 and using a non-constant getter
function v(). Once we make these changes,
we should be able to use the struct 
AgentNodeType instances as tree/node values.
*/

// Node Class Definition

class AgentNode {
  private:
    AgentType value;
  public:
    AgentNode(AgentType v);
    void node_print() const;
    AgentType& v();
    TransFunc state_trans();
    const std::string& description() const;
    const std::string& q_next() const;
    const std::string& a_prev() const;
    bool is_active() const;
    std::string to_string() const;
};



AgentNode::AgentNode(AgentType v)
{
  value = v;
};



AgentType& AgentNode::v()
{
  return value;
};


// special getters for AgentNodes 
TransFunc AgentNode::state_trans(){
  return value.state_trans;
}


const std::string& AgentNode::description() const
{
  return value.description;
};


const std::string& AgentNode::q_next() const
{
  return value.question_next;
};



bool AgentNode::is_active() const
{
  return value.is_active;
};



const std::string& AgentNode::a_prev() const
{
  return value.answer_previous;
};


void AgentNode::node_print() const
{
  std::cout << "description: " << description() << std::endl;
  std::cout << "question next: " << q_next() << std::endl;
  std::cout << "answer previous: " << a_prev() << std::endl;
  std::cout << "is active: " << std::boolalpha << is_active() << std::endl;
}


// human-readable one-line summary
std::string AgentNode::to_string() const
{
  return "AgentNode(description=" + quote(description()) + ")";
}



//---------------------------------------------------

// NODE EQUALITY AND NODE HASH

// defines Node equality; two nodes are equal iff their values are equal
struct AgentNodeEqual {
  bool operator()(AgentNode lhs, AgentNode rhs) const {
    return lhs.v() == rhs.v();
  }
};


// adds hash to node class, uses hash of the node value
struct AgentNodeHash {
  std::size_t operator()(AgentNode& n) const {
    std::size_t hsh = std::hash<AgentType>{}(n.v());
    return hsh;
  }
};

/*
struct AgentType {
  std::string description;
  std::string question_next;
  bool is_active = false;
  LMState(*state_trans)(LMState);
  std::string answer_previous; 
};
*/

//---------------------------------------------------------

// NODE POINTER HASH AND NODE POINTER EQUALITY 

// Custom Hash: Hashes the 'value' member of the pointed-to object
struct AgentPtrHash {
  std::size_t operator()(AgentNode* ptr) const {
    return std::hash<AgentType>{}( (ptr -> v()) );
  }
};


// Custom Equal: Compares the 'value' member of the pointed-to objects
struct AgentPtrEqual {
  bool operator()(AgentNode* lhs, AgentNode* rhs) const {
    return (lhs -> v()) == (rhs -> v());
  }
};


#endif // AGENTNODE_H

