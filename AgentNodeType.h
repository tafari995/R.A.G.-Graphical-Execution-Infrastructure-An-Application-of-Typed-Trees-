#include "LMState.h"

using TransFunc = LMState& (*)(LMState&);

struct AgentType {
  std::string description;
  std::string question_next;
  bool is_active = false;
  TransFunc state_trans = s_identity;
  std::string answer_previous; 
  
  // should supply equals by field in C++
  bool operator==(const AgentType& other) const {
    bool component_equals = (description==other.description) && 
      (question_next==other.question_next) && 
      (is_active==other.is_active) && 
      (answer_previous==other.answer_previous);
    return component_equals;
  };
};

namespace std {
  template <>
  struct hash<AgentType> {
    size_t operator()(const AgentType& a) const {
      size_t h = std::hash<string>{}(a.description);
      auto mix = [&h](size_t x) {
        h ^= x + 0x9e3779b9 + (h << 6) + (h >> 2);
      };
      mix(hash<string>{}(a.question_next));
      mix(hash<string>{}(a.answer_previous));
      return h;
    }
  };
};