// agent_module.cpp
//
// Entry point of the `agent_graphs` Python module. All binding work lives in
// the three binding files; this file only calls them, in dependency order:
//
//   1. bind_io_lmstate.h  - IOPair, IOPairVector, LMState
//   2. bind_agent_type.h  - transitions f, g, s_identity; AgentType
//                           (needs LMState from step 1)
//   3. bind_node_tree.h   - AgentNode, AgentTreeClass
//                           (needs AgentType and the transition registry from 2)
//
// Why the binding files are headers rather than separate .cpp files: your
// project headers define non-inline functions (s_identity, f, g, the AgentNode
// methods, ...), so the whole module has to be ONE translation unit, otherwise
// the linker reports duplicate symbols. Do not compile the three files on
// their own; CMake builds only this file.

#include "bind_io_lmstate.h"
#include "bind_agent_type.h"
#include "bind_node_tree.h"

PYBIND11_MODULE(agent_graphs, m)
{
    m.doc() = "Python bindings for the AgentNode / AgentTreeClass agent graph";

    agent_bind::bind_io_lmstate(m);   // 1
    agent_bind::bind_agent_type(m);   // 2
    agent_bind::bind_node_tree(m);    // 3
}
