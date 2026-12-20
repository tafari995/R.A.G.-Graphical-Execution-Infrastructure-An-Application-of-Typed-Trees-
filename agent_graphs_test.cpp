#include "AgentNode.h"
#include "AgentHelpers.h"
#include "AgentTreeClass.h"
#include "StateTransitions.h"


LMState& do_node(LMState& state, AgentNode* nptr)
{
  (nptr -> v()).is_active = true;
  auto s_t = nptr -> state_trans();
  state = s_t(state);
  state.commit_history();
  IOPair last_logged = state.message_history.back();
  std::cout << last_logged.output << std::endl;
  (nptr -> v()).is_active = false;
  return state;
}


int main(){
  std::cout << "\n";

  LMState state;
  state.lm_input = "hi friend!";
  state.lm_output = "oh hi! didn't see you there, how are you?!'";

  AgentType processor;
  processor.description = "some ol idempotent function bullshit ;P";
  processor.question_next = "what's the meaning of life?";
  processor.answer_previous = "pineapples";
  processor.state_trans = f;

  AgentNode processor_node(processor);
  AgentNode* pn = &processor_node;

  AgentType finisher;
  finisher.description = "literally the fucking identity";
  finisher.question_next = "Is it better, to have loved and lost?";
  finisher.answer_previous = "pineapples";
  finisher.state_trans = g;

  AgentNode finisher_node(finisher);
  AgentNode* fn = &finisher_node;
  
  AgentTreeClass treeobj(pn);

  treeobj.insert_child(pn,fn);
  
  state = do_node(state,fn);
  //std::cout << state.lm_output << std::endl;
  state = do_node(state,pn);
  //std::cout << state.lm_output << std::endl;
  state = do_node(state,fn);
  
  return 0;
}