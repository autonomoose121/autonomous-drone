/**
 * @file state_machine.hpp
 * @brief A small flag-driven finite state machine.
 *
 * Each State has a list of states it may move to and a set of boolean flags.
 * StateMachine::step() moves to the first allowed next state whose flags are all true.
 */
#ifndef STATE_MACHINE__STATE_MACHINE_HPP_
#define STATE_MACHINE__STATE_MACHINE_HPP_

#include <string>
#include <vector>
#include <unordered_map>
#include <memory>
#include <stdexcept>
#include "state_machine/visibility_control.h"



namespace state_machine {

  /**
   * @brief One state of the machine: a name, its allowed next states and its entry flags.
   *
   * The machine enters this state once every one of its flags is true.
   * A state with no flags is entered as soon as it can be reached.
   */
  class State {
    public:
      /**
       * @param name    Unique name used to look the state up.
       * @param initial True if the machine starts in this state.
       * @param final   True if this is an end state; step() never leaves it.
       * @throws std::invalid_argument if both initial and final are true.
       */
      State(std::string name, bool initial = false, bool final = false);
      
      /// Allows a transition from this state to @p state. Null pointers are ignored with an error message.
      void add_transition_state(const State* state);

      /// Calls add_transition_state() for each state, in order. Order sets priority in StateMachine::step().
      void add_transition_states(const std::vector<const State*>& transition_states);

      /// Adds entry flags, all starting as false. Flags that already exist keep their value.
      void add_flags(const std::vector<std::string>& flags);


      /// @return The state's name.
      const std::string& get_name() const { return name_; }

      /// @return The states this state may move to, in priority order.
      const std::vector<const State*>& get_transition_states() const { return transition_states_; }

      /// @return The entry flags and their current values.
      const std::unordered_map<std::string, bool>& get_flags() const { return flags_; }

      /// @return True if the machine starts in this state.
      bool is_initial() const { return initial_; }

      /// @return True if this is an end state. The machine stops stepping once it gets here.
      bool is_final() const { return final_; }

      /**
       * @brief Sets the value of an existing entry flag.
       * @throws std::out_of_range if the flag was not added with add_flags().
       */
      void set_flag(const std::string& flag_name, bool value) { this->flags_.at(flag_name) = value; };
      
    private: 
      std::string name_;
      std::vector<const State*> transition_states_;     ///< Allowed next states, not owned.
      std::unordered_map<std::string, bool> flags_;     ///< Entry flags: name -> value.
      bool initial_;
      bool final_;
  };
  
  /**
   * @brief Owns a set of states and moves between them based on their flags.
   *
   * Meant to be inherited: the subclass sets flags as events happen and calls step() regularly.
   */
  class StateMachine {
  public:
    /**
     * @brief Takes ownership of the states and starts in the initial one.
     * @throws std::logic_error if there is not exactly one initial state.
     */
    StateMachine(std::vector<std::unique_ptr<State>> states);

    virtual ~StateMachine() = default;

    protected:
      /**
       * @brief Finds the initial state and makes it the current state.
       * @throws std::logic_error if there is not exactly one initial state.
       */
      void find_initial_state();
      /**
       * @brief Looks up a state by name.
       * @return The matching state. Never null.
       * @throws std::invalid_argument if no state has that name.
       */
      State* find_state(const std::string& state_name);
      /**
       * @brief Moves to the first allowed next state whose flags are all true.
       *
       * Moves at most one state per call. The new state's flags are reset to false
       * on entry. Does nothing if the current state is final or no next state is ready.
       */
      void step();

      /// @return All states owned by the machine.
      const std::vector<std::unique_ptr<State>>& get_states() const { return states_; }

      /// @return The state the machine started in.
      const State* get_initial_state() const { return initial_state_; }

      /// @return The state the machine is in now.
      const State* get_current_state() const { return current_state_; }

      /**
       * @brief Sets a flag on the state named @p state_name.
       *
       * Does nothing if no state has that name.
       * @throws std::out_of_range if the state has no such flag.
       */
      void set_flag(const std::string& state_name,const std::string& flag_name, bool value);
    private:
      std::vector<std::unique_ptr<State>> states_;
      const State* initial_state_ = nullptr;
      const State* current_state_ = nullptr;
  };

}  // namespace state_machine

#endif  // STATE_MACHINE__STATE_MACHINE_HPP_
