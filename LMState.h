#ifndef LMSTATE_H
#define LMSTATE_H
#include <iostream>
#include <string>
#include <utility>
#include <vector>

// Quotes a string for one-line display, escaping the characters that would
// break the line. Used by the to_string() members below.
inline std::string quote(const std::string& s){
  std::string out = "\"";
  for(char c : s){
    switch(c){
      case '\\': out += "\\\\"; break;
      case '"':  out += "\\\""; break;
      case '\n': out += "\\n";  break;
      case '\r': out += "\\r";  break;
      case '\t': out += "\\t";  break;
      default:   out += c;
    }
  }
  return out + "\"";
}

struct IOPair {
  std::string input = "";
  std::string output = "";
  IOPair(std::string arg1, std::string arg2){
    input = arg1;
    output = arg2;
  }

  // equality by field
  bool operator==(const IOPair& other) const {
    return (input==other.input) && (output==other.output);
  }
  bool operator!=(const IOPair& other) const {
    return !(*this == other);
  }

  // human-readable one-line summary
  std::string to_string() const {
    return "IOPair(input=" + quote(input) + ", output=" + quote(output) + ")";
  }
};

// lets an IOPair be streamed: std::cout << pair
inline std::ostream& operator<<(std::ostream& os, const IOPair& p){
  return os << p.to_string();
}

struct LMState {
  std::string lm_input;
  std::string lm_output;
  std::vector<IOPair> message_history;

  LMState(){
    lm_input = "";
    lm_output = "";
    message_history.emplace_back(lm_input,lm_output);
  }

  // same as the default constructor (so the history still starts with the
  // empty entry), then sets the given input and output
  LMState(std::string input, std::string output) : LMState() {
    lm_input = std::move(input);
    lm_output = std::move(output);
  }

  void commit_history(){
    message_history.emplace_back(lm_input,lm_output);
  }

  // equality by field, including the whole history
  bool operator==(const LMState& other) const {
    return (lm_input==other.lm_input) &&
      (lm_output==other.lm_output) &&
      (message_history==other.message_history);
  }
  bool operator!=(const LMState& other) const {
    return !(*this == other);
  }

  // human-readable one-line summary (the history is only counted)
  std::string to_string() const {
    return "LMState(lm_input=" + quote(lm_input) +
      ", lm_output=" + quote(lm_output) +
      ", message_history=<" + std::to_string(message_history.size()) + " entries>)";
  }
};

inline std::ostream& operator<<(std::ostream& os, const LMState& s){
  return os << s.to_string();
}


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
