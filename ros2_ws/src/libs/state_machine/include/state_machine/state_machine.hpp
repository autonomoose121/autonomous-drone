#ifndef STATE_MACHINE__STATE_MACHINE_HPP_
#define STATE_MACHINE__STATE_MACHINE_HPP_

#include <string>
#include <vector>
#include <unordered_map>
#include <memory>
#include <stdexcept>
#include "state_machine/visibility_control.h"



namespace state_machine {

  class State {
    public:
      State(std::string name, bool initial = false, bool final = false);
      
      void add_transition_state(const State* state);
      void add_transition_states(const std::vector<const State*>& transition_states);
      void add_flags(const std::vector<std::string>& flags);

      const std::string& get_name() const { return name_; }
      const std::vector<const State*>& get_transition_states() const { return transition_states_; }
      const std::unordered_map<std::string, bool>& get_flags() const { return flags_; }
      bool is_initial() const { return initial_; }
      bool is_final() const { return final_; }

      void set_flag(const std::string& flag_name, bool value) { this->flags_.at(flag_name) = value; };
      
    private: 
      std::string name_;
      std::vector<const State*> transition_states_;
      std::unordered_map<std::string, bool> flags_;
      bool initial_;
      bool final_;
  };
  
  class StateMachine {
  public:
    StateMachine(std::vector<std::unique_ptr<State>> states);

    virtual ~StateMachine() = default;

    protected:
      void find_initial_state();
      State* find_state(const std::string& state_name);
      void step();

      const std::vector<std::unique_ptr<State>>& get_states() const { return states_; }
      const State* get_initial_state() const { return initial_state_; }
      const State* get_current_state() const { return current_state_; }

      void set_flag(const std::string& state_name,const std::string& flag_name, bool value);
    private:
      std::vector<std::unique_ptr<State>> states_;
      const State* initial_state_ = nullptr;
      const State* current_state_ = nullptr;
  };

}  // namespace state_machine

#endif  // STATE_MACHINE__STATE_MACHINE_HPP_
