// bind_node_tree.h   (binding file 3 of 3)
//
// Exposes AgentNode (AgentNode.h) and AgentTreeClass (AgentTreeClass.h).
// The classes themselves were adjusted (see AgentTreeClass.h) so almost every
// method can be bound directly, without wrapper lambdas.
//
// Ideas in this file
// ------------------
// * AgentNode(AgentType) copies the AgentType it is given. To read or change
//   the node's own value use node.v(), which returns a live reference
//   (reference_internal: it also keeps the node alive while you hold it).
//   WARNING: AgentPtrHash hashes description, question_next and
//   answer_previous. Changing any of those through node.v() while the node is
//   inside an AgentTreeClass changes its hash and corrupts the tree's lookups.
//   is_active and state_trans are not hashed, so they are safe to change.
//
// * AgentTreeClass stores raw AgentNode* and never owns them. Nodes created in
//   Python are owned by Python, so every method that makes the tree remember a
//   node uses py::keep_alive<1, N>: the tree keeps those node objects alive.
//
// * Methods returning containers of nodes (sets from get_full_family / get_ch
//   / foliate_to, the vector from get_ancestry_vector) are converted by
//   pybind11/stl.h. They are bound with return_value_policy::reference so the
//   Python set/list holds the ORIGINAL node objects; the default policy would
//   copy the nodes. get_ancestry is bound to get_ancestry_vector, which wraps
//   the raw new[]'d array of the C++ get_ancestry (and frees it) in a vector:
//   Python gets [lost_node, parent, ..., root], or [] if the node isn't found.
//
// * Methods that print with std::cout use py::call_guard<Redirect>() so the
//   text goes through Python's sys.stdout.
//
// * Child sets compare nodes by value (AgentPtrEqual), so give every node in a
//   tree a distinct (description, question_next, answer_previous).

#ifndef BIND_NODE_TREE_H
#define BIND_NODE_TREE_H

#include "bind_agent_type.h"   // Redirect, trans_to_py(), stl.h

#include "AgentNode.h"
#include "AgentHelpers.h"      // contains `using namespace std;`
#include "AgentTreeClass.h"

namespace agent_bind {

// A TreeResult becomes a plain dict, so Python and later FastAPI can pass it
// on without parsing printed text:
//   {"ok": True, "error": "none", "message": "ok", "depth": 2}
//   {"ok": False, "error": "still_a_parent", "message": "..."}
// "depth" is present only when tree_search finds the node.
inline std::string tree_error_name(TreeError e)
{
    switch( e ){
        case TreeError::None:           return "none";
        case TreeError::StillAParent:   return "still_a_parent";
        case TreeError::ParentNotFound: return "parent_not_found";
        case TreeError::ChildNotFound:  return "child_not_found";
        case TreeError::NotInFamily:    return "not_in_family";
        case TreeError::NotConnected:   return "not_connected";
        case TreeError::NotFound:       return "not_found";
    }
    return "unknown";
}

inline std::string tree_error_message(TreeError e)
{
    switch( e ){
        case TreeError::None:
            return "ok";
        case TreeError::StillAParent:
            return "That node still has children. Remove its children first.";
        case TreeError::ParentNotFound:
            return "The parent node is not in the tree.";
        case TreeError::ChildNotFound:
            return "That child is not attached to the parent.";
        case TreeError::NotInFamily:
            return "That node is not in the family of nodes.";
        case TreeError::NotConnected:
            return "That node is not connected to the root.";
        case TreeError::NotFound:
            return "That node was not found in the tree.";
    }
    return "unknown error";
}

inline py::dict tree_result_to_py(const TreeResult& r)
{
    py::dict d;
    d["ok"] = r.ok();
    d["error"] = tree_error_name(r.error);
    d["message"] = tree_error_message(r.error);
    if( r.depth >= 0 ){
        d["depth"] = r.depth;
    }
    return d;
}

inline void bind_node_tree(py::module_& m)
{
    // ---------------------------------------------------------- AgentNode
    py::class_<AgentNode>(m, "AgentNode",
        "Tree node holding an AgentType. Use v() for the live value.")
        .def(py::init<AgentType>(), py::arg("value"))
        .def("node_print", &AgentNode::node_print,
             py::call_guard<Redirect>(),
             "Print description, question next, answer previous and is active.")
        .def("v", &AgentNode::v, py::return_value_policy::reference_internal,
             "The node's AgentType, by reference: changes write through to the node.")
        // Lambda only because TransFunc (a C function pointer) must become the
        // bound Python function; see bind_agent_type.h.
        .def("state_trans",
             [](AgentNode& n) { return trans_to_py(n.state_trans()); },
             "The node's transition function (one of f, g, s_identity).")
        .def("description", &AgentNode::description)
        .def("q_next", &AgentNode::q_next)
        .def("a_prev", &AgentNode::a_prev)
        .def("is_active", &AgentNode::is_active)
        .def("__repr__", &AgentNode::to_string);

    // ----------------------------------------------------- AgentTreeClass
    py::class_<AgentTreeClass>(m, "AgentTreeClass",
        "Tree of AgentNodes. Child sets compare nodes by value (AgentPtrEqual), "
        "so give every node in a tree a distinct (description, question_next, "
        "answer_previous).")
        // The tree keeps its root alive (arg 2; arg 1 is self).
        .def(py::init<AgentNode*>(),
             py::arg("root").none(false), py::keep_alive<1, 2>())

        .def("get_full_family", &AgentTreeClass::get_full_family,
             py::return_value_policy::reference,
             "Set of every node the tree knows about.")

        .def("tree_print", &AgentTreeClass::tree_print,
             py::call_guard<Redirect>(),
             "Print every parent and its children.")

        .def("get_ch", &AgentTreeClass::get_ch,
             py::arg("node").none(false), py::return_value_policy::reference,
             "Set of children of `node` (empty if it has none).")

        .def("is_parent", &AgentTreeClass::is_parent,
             py::arg("node").none(false),
             "True if `node` is a key (parent) in the tree.")

        .def("insert_child", &AgentTreeClass::insert_child,
             py::arg("parent").none(false), py::arg("baby").none(false),
             py::keep_alive<1, 2>(), py::keep_alive<1, 3>())

        .def("abort_child",
             [](AgentTreeClass& t, AgentNode* parent, AgentNode* baby) {
                 return tree_result_to_py(t.abort_child(parent, baby));
             },
             py::arg("parent").none(false), py::arg("baby").none(false),
             "Detach `baby` from `parent`. Returns a dict with ok, error and "
             "message.")

        .def("is_tree_still", &AgentTreeClass::is_tree_still,
             py::call_guard<Redirect>(),
             "Sanity check: True if child sets are disjoint and the family is "
             "fully accounted for.")

        .def("tree_search",
             [](AgentTreeClass& t, AgentNode* lost_node) {
                 return tree_result_to_py(t.tree_search(lost_node));
             },
             py::arg("lost_node").none(false),
             "Find the depth of `lost_node` below the root. Returns a dict with "
             "ok, error and message; on success it also has `depth`.")

        .def("foliate_to", &AgentTreeClass::foliate_to,
             py::arg("lost_node").none(false), py::return_value_policy::reference,
             "List of sets, one per depth, from the root down to (but not "
             "including) the level containing `lost_node`. Empty if the node "
             "is the root or isn't in the tree.")

        .def("get_ancestry", &AgentTreeClass::get_ancestry_vector,
             py::arg("lost_node").none(false), py::return_value_policy::reference,
             "[lost_node, parent, ..., root]; empty list if not found.")

        .def("rotate_to",
             [](AgentTreeClass& t, AgentNode* lost_node) {
                 return tree_result_to_py(t.rotate_to(lost_node));
             },
             py::arg("lost_node").none(false),
             py::keep_alive<1, 2>(),
             "Re-root the tree at `lost_node`. Returns a dict with ok, error "
             "and message.");
}

}  // namespace agent_bind

#endif  // BIND_NODE_TREE_H
