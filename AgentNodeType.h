#ifndef AGENTNODETYPE_H
#define AGENTNODETYPE_H
#include "LMState.h"
#include <string>
#include <utility>

using TransFunc = LMState& (*)(LMState&);

struct AgentType {
  std::string description;
  std::string question_next;
  bool is_active = false;
  TransFunc state_trans = s_identity;
  std::string answer_previous;

  // every argument is optional; AgentType() is the old default construction
  explicit AgentType(std::string description = "",
                     std::string question_next = "",
                     bool is_active = false,
                     TransFunc state_trans = s_identity,
                     std::string answer_previous = "")
    : description(std::move(description)),
      question_next(std::move(question_next)),
      is_active(is_active),
      state_trans(state_trans),
      answer_previous(std::move(answer_previous)) {}

  // should supply equals by field in C++
  bool operator==(const AgentType& other) const {
    bool component_equals = (description==other.description) &&
      (question_next==other.question_next) &&
      (is_active==other.is_active) &&
      (answer_previous==other.answer_previous);
    return component_equals;
  };
  bool operator!=(const AgentType& other) const {
    return !(*this == other);
  }

  // human-readable one-line summary (state_trans is a bare function pointer
  // with no name, so it is left out)
  std::string to_string() const {
    return "AgentType(description=" + quote(description) +
      ", question_next=" + quote(question_next) +
      ", is_active=" + (is_active ? "true" : "false") +
      ", answer_previous=" + quote(answer_previous) + ")";
  }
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

#endif // AGENTNODETYPE_H
