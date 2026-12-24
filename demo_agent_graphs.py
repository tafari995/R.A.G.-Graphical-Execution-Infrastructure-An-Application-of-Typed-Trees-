"""demo_agent_graphs.py

Exercises the pybind11 bindings of the C++ agent-graph code: IOPair, LMState,
AgentType, AgentNode, AgentTreeClass and the transitions f / g / s_identity.
The first half re-creates your agent_graphs_test.cpp in Python.

Build first:
    cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build -j
then run:
    python demo_agent_graphs.py
"""

import os
import sys

# The CMake build drops the module next to this file; also try ./build.
_here = os.path.dirname(os.path.abspath(__file__))
for _p in (_here, os.path.join(_here, "build")):
    if _p not in sys.path:
        sys.path.insert(0, _p)

try:
    from agent_graphs import (AgentNode, AgentTreeClass, AgentType, IOPair,
                              LMState, f, g, s_identity)
except ImportError as exc:
    sys.exit(f"Could not import agent_graphs ({exc}).\n"
             "Build it first: cmake -S . -B build && cmake --build build")


def section(title):
    print(f"\n=== {title} ===")


# ============================================================ data classes
section("IOPair, LMState, AgentType behave like data classes")

pair = IOPair(input="hello", output="world")
print(pair)
assert (pair.input, pair.output) == ("hello", "world")
pair.output = "there"
assert pair == IOPair("hello", "there")
assert IOPair(pair) == pair and IOPair(pair) is not pair   # copy constructor

state = LMState(lm_input="hi friend!")        # keyword construction
print(state)
assert state.lm_input == "hi friend!" and state.lm_output == ""
assert len(state.message_history) == 1        # C++ ctor records one empty entry

# message_history is a LIVE view of the C++ vector, not a copy:
state.message_history.append(IOPair("a", "b"))
assert len(state.message_history) == 2
assert state.message_history[1] == IOPair("a", "b")
assert IOPair("a", "b") in state.message_history
state.message_history = [IOPair("x", "y")]    # assignment from a Python list
assert len(state.message_history) == 1 and state.message_history[0].input == "x"
print(state.message_history)

state2 = LMState(state)                       # copy constructor (a deep copy)
state2.lm_input = "changed"
assert state.lm_input == "hi friend!" and state2 != state

agent = AgentType(description="demo", question_next="q?", answer_previous="a!",
                  state_trans=f)
print(agent)
assert agent.description == "demo" and agent.is_active is False
assert agent.state_trans is f                  # reads back as the bound function
assert AgentType().state_trans is s_identity   # C++ default
agent.state_trans = g
assert agent.state_trans is g

try:
    agent.state_trans = lambda s: s            # can't be stored in a C function pointer
    raise AssertionError("expected TypeError")
except TypeError as exc:
    print("TypeError as expected:", exc)

# ============================================================ transitions
section("Transitions f, g, s_identity")

s = LMState(lm_input="x", lm_output="y")
assert f(s) is s                               # same object back (policy: reference)
assert (s.lm_input, s.lm_output) == ("Floss", "happy Holidays!")

s = LMState(lm_input="oat cookies", lm_output="keep me")
f(s)
assert s.lm_output == "keep me" and s.lm_input == "Floss"   # the 'oat cookies' branch

s = LMState(lm_input="x", lm_output="y")
assert g(s) is s and (s.lm_input, s.lm_output) == ("x", "y")

s = LMState(lm_input="x", lm_output="y")
s.commit_history()
assert len(s.message_history) == 2
s_identity(s)
assert (s.lm_input, s.lm_output) == ("", "") and len(s.message_history) == 1
print("f, g, s_identity OK")

# ============================================================ AgentNode
section("AgentNode")

processor = AgentType(description="some ol idempotent function",
                      question_next="what's the meaning of life?",
                      answer_previous="pineapples", state_trans=f)
finisher = AgentType(description="literally the identity",
                     question_next="Is it better, to have loved and lost?",
                     answer_previous="pineapples", state_trans=g)

pn = AgentNode(processor)
fn = AgentNode(finisher)
assert pn.description() == "some ol idempotent function"
assert pn.q_next() == "what's the meaning of life?"
assert pn.a_prev() == "pineapples"
assert pn.is_active() is False
assert pn.state_trans() is f and fn.state_trans() is g
print(pn)
pn.node_print()

# v() is a live reference into the node (AgentNode(...) itself copied the value):
pn.v().is_active = True
assert pn.is_active() is True
pn.v().is_active = False
processor.is_active = True                     # the original struct is detached
assert pn.is_active() is False


# ============================================= agent_graphs_test.cpp, in Python
section("do_node on a two-node tree (mirrors agent_graphs_test.cpp)")


def do_node(state, node):
    node.v().is_active = True
    state = node.state_trans()(state)
    state.commit_history()
    last_logged = state.message_history[-1]
    print(last_logged.output)
    node.v().is_active = False
    return state


state = LMState()
state.lm_input = "hi friend!"
state.lm_output = "oh hi! didn't see you there, how are you?!'"

treeobj = AgentTreeClass(pn)
treeobj.insert_child(pn, fn)

state = do_node(state, fn)
state = do_node(state, pn)
state = do_node(state, fn)
assert [m.output for m in state.message_history][1:] == [
    "oh hi! didn't see you there, how are you?!'", "happy Holidays!", "happy Holidays!"]
assert len(state.message_history) == 4


# ============================================================ AgentTreeClass
section("AgentTreeClass: every method")


def make_node(name, trans):
    return AgentNode(AgentType(description=name, question_next="q:" + name,
                               answer_previous="a:" + name, state_trans=trans))


def names(nodes):
    return sorted(n.description() for n in nodes)


# Child sets compare nodes by value, so every node below is distinct.
#
#            planner
#           /       \
#     researcher    writer
#         |            |
#     searcher       editor
planner = make_node("planner", f)
researcher = make_node("researcher", f)
writer = make_node("writer", g)
searcher = make_node("searcher", f)
editor = make_node("editor", g)

tree = AgentTreeClass(planner)
tree.insert_child(planner, researcher)
tree.insert_child(planner, writer)
tree.insert_child(researcher, searcher)
tree.insert_child(writer, editor)

section("tree_print()")
tree.tree_print()

section("get_ch, is_parent, get_full_family")
assert names(tree.get_ch(planner)) == ["researcher", "writer"]
assert researcher in tree.get_ch(planner)       # the same Python object comes back
assert names(tree.get_ch(searcher)) == []       # leaf -> empty set
assert tree.is_parent(researcher) and not tree.is_parent(searcher)
assert names(tree.get_full_family()) == ["editor", "planner", "researcher",
                                         "searcher", "writer"]
print("family:", names(tree.get_full_family()))

section("is_tree_still / tree_search")
assert tree.is_tree_still() is True
res = tree.tree_search(editor)
print("tree_search(editor):", res)
assert res["ok"] is True and res["error"] == "none" and res["depth"] == 2
stranger = AgentNode(AgentType(description="stranger"))
res = tree.tree_search(stranger)
print("tree_search(stranger):", res)
assert res["ok"] is False and res["error"] == "not_found" and "depth" not in res

section("foliate_to / get_ancestry")
levels = tree.foliate_to(searcher)
print("levels above searcher:", [names(level) for level in levels])
assert [names(level) for level in levels] == [["planner"], ["researcher", "writer"]]
lineage = tree.get_ancestry(searcher)
print("lineage:", [n.description() for n in lineage])
assert lineage == [searcher, researcher, planner]
assert tree.get_ancestry(AgentNode(AgentType(description="stranger"))) == []

section("abort_child")
res = tree.abort_child(writer, editor)
print("abort_child(writer, editor):", res)
assert res["ok"] is True and res["error"] == "none"
assert names(tree.get_ch(writer)) == []
tree.insert_child(writer, editor)
assert names(tree.get_ch(writer)) == ["editor"]

# A parent cannot be aborted while it still has children.
res = tree.abort_child(planner, researcher)
print("abort_child(planner, researcher):", res)
assert res["ok"] is False and res["error"] == "still_a_parent"
assert names(tree.get_ch(planner)) == ["researcher", "writer"]

# is_active is not part of the hash, so toggling it leaves the tree intact:
researcher.v().is_active = True
assert tree.is_parent(researcher)
researcher.v().is_active = False

section("rotate_to: make searcher the new root")
res = tree.rotate_to(stranger)
print("rotate_to(stranger):", res)
assert res["ok"] is False and res["error"] == "not_in_family"

res = tree.rotate_to(searcher)
print("rotate_to(searcher):", res)
assert res["ok"] is True and res["error"] == "none"
tree.tree_print()
assert names(tree.get_ch(searcher)) == ["researcher"]
assert names(tree.get_ch(researcher)) == ["planner"]
assert names(tree.get_ch(planner)) == ["writer"]
res = tree.tree_search(editor)
assert res["ok"] is True and res["depth"] == 4
assert tree.is_tree_still() is True

print("\nAll checks passed.")
