#ifndef LMSTATE_H
#define LMSTATE_H
#include <iostream>
#include <string>
#include <vector>

struct IOPair {
  std::string input = ""; 
  std::string output = "";
  IOPair(std::string arg1, std::string arg2){
    input = arg1;
    output = arg2;
  }
};

struct LMState {
  std::string lm_input;
  std::string lm_output;
  std::vector<IOPair> message_history;
  
  LMState(){
    lm_input = "";
    lm_output = "";
    message_history.emplace_back(lm_input,lm_output);
  }
  
  void commit_history(){
    message_history.emplace_back(lm_input,lm_output);
  }
};


LMState& s_identity(LMState& state){
  state.lm_input = "";
  state.lm_output = "";
  state.message_history.clear();
  state.message_history.emplace_back(
    state.lm_input,
    state.lm_output
  );
  return state;
};

#endif // LMSTATE_H