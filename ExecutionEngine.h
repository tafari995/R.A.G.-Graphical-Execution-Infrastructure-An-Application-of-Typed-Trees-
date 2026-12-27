#ifndef EXECUTIONENGINE_H
#define EXECUTIONENGINE_H
#include "AgentTreeClass.h"
#include <iostream>
#include <string>
#include <vector>

struct StepResult {
  AgentNode* next;                 // nullptr: a leaf ran, execution is over
  std::vector<std::string> trace;  // what happened at the active node
};

inline LMState& do_node(LMState& state, AgentNode* nptr)
{
  (nptr->v()).is_active = true;
  auto s_t = nptr->state_trans();
  state = s_t(state);
  state.commit_history();
  std::cout << state.message_history.back().output << std::endl;
  (nptr->v()).is_active = false;
  return state;
}

// Runs one node. `state` is updated in place, so it persists between calls.
// `active` must be a non-null node of `tree`.
inline StepResult run_step(LMState& state, const AgentTreeClass& tree, AgentNode* active)
{
  StepResult result{nullptr, {}};
  std::vector<std::string>& trace = result.trace;

  trace.push_back("visit: " + active->description());
  trace.push_back("input: " + state.lm_input);

  const size_t logged = state.message_history.size();
  do_node(state, active);
  for (size_t i = logged; i < state.message_history.size(); ++i)
    trace.push_back("output: " + state.message_history[i].output);

  const AgentPtrSet& children = tree.get_ch(active);
  if (children.empty()) {
    trace.push_back("leaf reached: execution complete");
    return result;
  }

  // Routing rule: a child 'expecting' state.lm_output
  for (AgentNode* child : children) {
    /* replace the == here with cosine similarity of embeddings being under 
    a threshold, or some other notion of comparison! */
    if (child->a_prev() == state.lm_output) {
      result.next = child;
      trace.push_back("next (answer matched): " + child->description());
      return result;
    }
  }
  result.next = *children.begin();
  trace.push_back("next (no match, arbitrary child): " + result.next->description());
  return result;
}

// Runs nodes from `start` until a leaf has executed, printing each trace.
inline void execute_tree(LMState& state, const AgentTreeClass& tree, AgentNode* start)
{
  for (AgentNode* node = start; node != nullptr; ) {
    StepResult step = run_step(state, tree, node);
    for (const auto& line : step.trace) std::cout << "  " << line << "\n";
    node = step.next;
  }
}

#endif // EXECUTIONENGINE_H
