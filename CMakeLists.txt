# CMakeLists.txt  (agent graph bindings)
#
# Builds agent_module.cpp (which includes the three binding files
# bind_io_lmstate.h, bind_agent_type.h and bind_node_tree.h) into a Python
# extension module named `agent_graphs` (agent_graphs*.so / .pyd) and drops it
# next to demo_agent_graphs.py so `python demo_agent_graphs.py` just works.
#
# Put this file in its own directory together with agent_module.cpp, the three
# bind_*.h files, demo_agent_graphs.py and your headers (AgentNode.h,
# AgentNodeType.h, AgentHelpers.h, AgentTreeClass.h, LMState.h,
# StateTransitions.h), or point at your headers with
#   -DAGENT_HEADER_DIR=/path/to/headers
#
# Requirements
#   - a C++17 compiler (g++, clang++, MSVC)
#   - CMake >= 3.15
#   - Python 3 with development files (on Ubuntu: sudo apt install python3-dev)
#   - pybind11, either of:
#       pip install pybind11        (found automatically), or
#       nothing -- it is downloaded with FetchContent (needs internet)
#
# Build
#   cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
#   cmake --build build -j
#   python demo_agent_graphs.py
#
# To build for a specific Python (e.g. a venv), add
#   -DPython_EXECUTABLE=/path/to/venv/bin/python
#
# Note: this builds a NATIVE Python extension. It is independent of the
# clang -> wasm build you use for agent_graphs_test.cpp.

cmake_minimum_required(VERSION 3.15...3.30)
project(agent_graphs LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

set(AGENT_HEADER_DIR "${CMAKE_CURRENT_SOURCE_DIR}" CACHE PATH
    "Directory containing the Agent*.h, LMState.h and StateTransitions.h headers")

# ---- Python -----------------------------------------------------------------
find_package(Python 3.8 COMPONENTS Interpreter Development.Module REQUIRED)
set(PYBIND11_FINDPYTHON ON)  # make pybind11 reuse the Python found above

# ---- pybind11 ---------------------------------------------------------------
# 1) a pip-installed pybind11 for this exact interpreter
execute_process(
  COMMAND "${Python_EXECUTABLE}" -m pybind11 --cmakedir
  OUTPUT_VARIABLE _pybind11_pip_dir
  OUTPUT_STRIP_TRAILING_WHITESPACE
  RESULT_VARIABLE _pybind11_pip_rc
  ERROR_QUIET)
if(_pybind11_pip_rc EQUAL 0)
  list(APPEND CMAKE_PREFIX_PATH "${_pybind11_pip_dir}")
endif()

# 2) any system / CMake-registered pybind11
find_package(pybind11 CONFIG QUIET)

# 3) otherwise download it
if(NOT pybind11_FOUND)
  message(STATUS "pybind11 not found locally; fetching it with FetchContent")
  include(FetchContent)
  FetchContent_Declare(
    pybind11
    GIT_REPOSITORY https://github.com/pybind/pybind11.git
    GIT_TAG        v3.0.1)
  FetchContent_MakeAvailable(pybind11)
endif()

# ---- The extension module ---------------------------------------------------
# The module name must match PYBIND11_MODULE(agent_graphs, m) in the .cpp.
# Single translation unit on purpose: the headers define non-inline functions,
# so the bind_*.h files are included by agent_module.cpp, not compiled alone.
pybind11_add_module(agent_graphs agent_module.cpp)

# Our own bind_*.h files live next to this file; the project headers may not.
target_include_directories(agent_graphs PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}" "${AGENT_HEADER_DIR}")

if(MSVC)
  target_compile_options(agent_graphs PRIVATE /W3)
else()
  target_compile_options(agent_graphs PRIVATE -Wall -Wextra)
endif()

# Put the built module next to the sources so the demo can import it.
set_target_properties(agent_graphs PROPERTIES
  LIBRARY_OUTPUT_DIRECTORY         "${CMAKE_CURRENT_SOURCE_DIR}"
  LIBRARY_OUTPUT_DIRECTORY_RELEASE "${CMAKE_CURRENT_SOURCE_DIR}"
  LIBRARY_OUTPUT_DIRECTORY_DEBUG   "${CMAKE_CURRENT_SOURCE_DIR}"
  RUNTIME_OUTPUT_DIRECTORY         "${CMAKE_CURRENT_SOURCE_DIR}"
  RUNTIME_OUTPUT_DIRECTORY_RELEASE "${CMAKE_CURRENT_SOURCE_DIR}"
  RUNTIME_OUTPUT_DIRECTORY_DEBUG   "${CMAKE_CURRENT_SOURCE_DIR}")
