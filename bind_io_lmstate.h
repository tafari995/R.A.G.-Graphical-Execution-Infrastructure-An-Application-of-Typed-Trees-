// bind_io_lmstate.h   (binding file 1 of 3)
//
// Exposes the plain data types from LMState.h to Python:
//     IOPair, IOPairVector (std::vector<IOPair>), LMState
//
// Everything that is only about these types (equality, printing, constructors)
// lives in LMState.h; this file just names it for Python. Python names match
// the C++ member names: IOPair.input / .output,
// LMState.lm_input / .lm_output / .message_history.
//
// Python-side behaviour comes from the C++ members:
//   ==            <- IOPair::operator==, LMState::operator==
//   repr(x)       <- to_string()
//   IOPair(other) <- the C++ copy constructor (there is no copy.copy support;
//                    these types hold only values, so a copy is a deep copy)
//
// message_history needs one extra step. pybind11/stl.h would COPY a
// std::vector on every access, so `state.message_history.append(x)` would
// silently change a temporary. Instead std::vector<IOPair> is made opaque
// (PYBIND11_MAKE_OPAQUE) and bound with py::bind_vector as IOPairVector: a
// live, mutable, list-like view of the real C++ vector. Its repr comes from
// IOPair's operator<<. Caveat: IOPair objects you get by indexing are
// references into the vector, so after anything that grows it
// (state.commit_history()) re-fetch elements instead of reusing old ones.

#ifndef BIND_IO_LMSTATE_H
#define BIND_IO_LMSTATE_H

#include <pybind11/pybind11.h>
#include <pybind11/iostream.h>
#include <pybind11/operators.h>
#include <pybind11/stl.h>
#include <pybind11/stl_bind.h>

#include <string>
#include <vector>

#include "LMState.h"

namespace py = pybind11;

// Must be at global scope, after IOPair is known and before any binding code.
PYBIND11_MAKE_OPAQUE(std::vector<IOPair>)

namespace agent_bind {

// Routes std::cout through Python's sys.stdout for the duration of a call.
// Used with py::call_guard<Redirect>() on methods that print.
using Redirect = py::scoped_ostream_redirect;

inline void bind_io_lmstate(py::module_& m)
{
    // ------------------------------------------------------------- IOPair
    py::class_<IOPair>(m, "IOPair",
        "One (input, output) exchange recorded in an LMState's history.")
        .def(py::init<std::string, std::string>(),
             py::arg("input") = "", py::arg("output") = "")
        .def(py::init<const IOPair&>())
        .def_readwrite("input", &IOPair::input)
        .def_readwrite("output", &IOPair::output)
        .def(py::self == py::self)
        .def("__repr__", &IOPair::to_string);

    // -------------------------------------------------------- IOPairVector
    py::bind_vector<std::vector<IOPair>>(m, "IOPairVector",
        "Mutable list-like view of a C++ std::vector<IOPair>.");
    // Allow `state.message_history = [IOPair(...), ...]`.
    py::implicitly_convertible<py::list, std::vector<IOPair>>();

    // ------------------------------------------------------------ LMState
    py::class_<LMState>(m, "LMState",
        "Language-model state: current input/output plus the message history.")
        .def(py::init<std::string, std::string>(),
             py::arg("lm_input") = "", py::arg("lm_output") = "")
        .def(py::init<const LMState&>())
        .def_readwrite("lm_input", &LMState::lm_input)
        .def_readwrite("lm_output", &LMState::lm_output)
        .def_readwrite("message_history", &LMState::message_history)
        .def("commit_history", &LMState::commit_history,
             "Append the current (lm_input, lm_output) to message_history.")
        .def(py::self == py::self)
        .def("__repr__", &LMState::to_string);
}

}  // namespace agent_bind

#endif  // BIND_IO_LMSTATE_H
