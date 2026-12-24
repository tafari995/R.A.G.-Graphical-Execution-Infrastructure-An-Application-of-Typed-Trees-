// bind_agent_type.h   (binding file 2 of 3)
//
// Exposes AgentType (AgentNodeType.h) and the LMState transition functions
// (StateTransitions.h: f, g; plus s_identity from LMState.h, which is the
// default value of AgentType::state_trans) to Python.
//
// Equality, printing and the keyword constructor's C++ side live in
// AgentNodeType.h; this file only names them for Python.
//
// The one idea here: TransFunc is a raw C function pointer
// --------------------------------------------------------
// A raw function pointer can't hold an arbitrary Python callable, so
// AgentType.state_trans only accepts the bound C++ transitions and reads back
// as that very same Python function object. Anything else raises TypeError.
// trans_registry() below maps function pointers <-> Python function objects.
// That conversion is the reason for the small lambdas in the AgentType binding
// (and in AgentNode.state_trans() in bind_node_tree.h). To expose another
// transition, bind it with register_transition() in bind_agent_type().
//
// The transitions return `LMState&` (a reference to their argument). They are
// bound with return_value_policy::reference, so pybind11 hands back the very
// same Python object you passed in: `state = f(state)` works and
// `f(state) is state`. The default policy would return a copy.

#ifndef BIND_AGENT_TYPE_H
#define BIND_AGENT_TYPE_H

#include "bind_io_lmstate.h"   // pybind11 headers, LMState binding

#include <string>
#include <utility>
#include <vector>

#include "AgentNode.h"          // AgentType (via AgentNodeType.h), TransFunc
#include "StateTransitions.h"   // f, g

namespace agent_bind {

// ------------------------------------------------------ transition registry
struct TransEntry {
    TransFunc fn;
    std::string name;
    py::object obj;  // the bound Python function
};

// Deliberately leaked: destroying py::objects during interpreter shutdown
// is a classic pybind11 crash.
inline std::vector<TransEntry>& trans_registry()
{
    static auto* registry = new std::vector<TransEntry>();
    return *registry;
}

// Binds `fn` as a module-level Python function and records it in the registry.
inline void register_transition(py::module_& m, const char* name, TransFunc fn,
                                const char* doc)
{
    m.def(name, fn, py::arg("state"), py::return_value_policy::reference, doc);
    py::object bound = m.attr(name);
    trans_registry().push_back(TransEntry{fn, name, bound});
}

// C pointer -> Python function (None if the pointer isn't registered).
// Also used by AgentNode.state_trans() in bind_node_tree.h.
inline py::object trans_to_py(TransFunc fn)
{
    for (const auto& e : trans_registry()) {
        if (e.fn == fn) {
            return e.obj;
        }
    }
    return py::none();
}

// Python function -> C pointer; TypeError if it isn't a registered transition.
inline TransFunc py_to_trans(const py::object& fn)
{
    for (const auto& e : trans_registry()) {
        if (e.obj.is(fn)) {
            return e.fn;
        }
    }
    std::string allowed;
    for (const auto& e : trans_registry()) {
        allowed += (allowed.empty() ? "" : ", ") + e.name;
    }
    throw py::type_error(
        "state_trans must be one of the bound C++ transition functions (" + allowed + ")");
}

inline void bind_agent_type(py::module_& m)
{
    // -------------------------------------------------------- transitions
    // (LMState must already be bound: call bind_io_lmstate() first.)
    register_transition(m, "f", ::f,
        "State transition: unless lm_input == 'oat cookies', set lm_output to "
        "'happy Holidays!'; then set lm_input to 'Floss'. Mutates and returns "
        "the same LMState.");
    register_transition(m, "g", ::g,
        "State transition: returns the LMState unchanged.");
    register_transition(m, "s_identity", ::s_identity,
        "Default transition of AgentType: clears lm_input, lm_output and the "
        "history (leaving one empty entry). Mutates and returns the same LMState.");

    // ---------------------------------------------------------- AgentType
    py::class_<AgentType>(m, "AgentType",
        "Value stored in an AgentNode. state_trans must be one of the bound "
        "transitions (f, g, s_identity); it defaults to s_identity.")
        // This lambda only converts the Python function given as state_trans
        // into the C function pointer AgentType's constructor expects.
        .def(py::init([](std::string description, std::string question_next,
                         bool is_active, const py::object& state_trans,
                         std::string answer_previous) {
                 return AgentType(std::move(description), std::move(question_next),
                                  is_active, py_to_trans(state_trans),
                                  std::move(answer_previous));
             }),
             py::arg("description") = "", py::arg("question_next") = "",
             py::arg("is_active") = false,
             py::arg("state_trans") = trans_to_py(::s_identity),
             py::arg("answer_previous") = "")
        .def(py::init<const AgentType&>())
        .def_readwrite("description", &AgentType::description)
        .def_readwrite("question_next", &AgentType::question_next)
        .def_readwrite("is_active", &AgentType::is_active)
        .def_property("state_trans",
            [](const AgentType& a) { return trans_to_py(a.state_trans); },
            [](AgentType& a, const py::object& fn) { a.state_trans = py_to_trans(fn); })
        .def_readwrite("answer_previous", &AgentType::answer_previous)
        // C++ equality ignores state_trans.
        .def(py::self == py::self)
        .def("__repr__", &AgentType::to_string);
}

}  // namespace agent_bind

#endif  // BIND_AGENT_TYPE_H
