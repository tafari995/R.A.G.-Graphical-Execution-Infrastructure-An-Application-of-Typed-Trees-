#include <iostream>

LMState& f(LMState& state){
  if(state.lm_input!="oat cookies"){
	  state.lm_output = "happy Holidays!";
  }
  state.lm_input = "Floss";
  return state;
}

LMState& g(LMState& state){
  return state;
}