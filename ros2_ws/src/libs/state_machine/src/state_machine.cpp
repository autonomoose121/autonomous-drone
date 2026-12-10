#include "state_machine/state_machine.hpp"
#include <iostream>

namespace state_machine {
    State::State(std::string name, bool initial, bool final) 
        : name_(name), initial_(initial), final_(final) {
        if (initial && final) {
            throw std::invalid_argument("State '" + name_ + "' cannot be initial and final");
        }
    }
        

    void State::add_transition_states(const std::vector<const State*>& transition_states) {
        for (const State* state : transition_states) {
            add_transition_state(state);
        }
    }

    void State::add_transition_state(const State* state) {
        if (state != nullptr) {
            this->transition_states_.push_back(state);
        } else {
            std::cerr << "Null pointer cannot be added to transition states" << "\n";
        }
    }

    void State::add_flags(const std::vector<std::string>& flags) {
        for (const auto& flag : flags) {
            flags_.emplace(flag, false);
        }
    }

    StateMachine::StateMachine(std::vector<std::unique_ptr<State>> states) : states_(std::move(states)) {
        find_initial_state();
    }

    void StateMachine::find_initial_state() {
        int initial_counter = 0;
        for (const auto &state : states_) {
            if (state->is_initial()) {
                initial_state_ = state.get();
                current_state_ = initial_state_;
                initial_counter++;
            }
        }

        if (initial_counter > 1) {
            throw std::logic_error("A finite state machine cannot have more than 1 initial state");
        } else if (initial_counter == 0) {
            throw std::logic_error("A finite state machine must have at least 1 initial state");
        }
    }

    State* StateMachine::find_state(const std::string& state_name) {
        for (const auto& state : states_) {
            if (state->get_name() == state_name) {
                return state.get();
            }
        }
        throw std::invalid_argument(state_name + " does not exist in the state machine");
    }

    void StateMachine::step() {
        bool ready;

        for (const State* state : current_state_->get_transition_states()) {
            ready = true;
            for (const auto& pair : state->get_flags()) {
                if (!pair.second) {
                    ready = false;
                    break;
                }
            }

            if (!ready) continue;

            std::cout << "Transitioning from " << current_state_->get_name() << " to " << state->get_name() << "\n";
            current_state_=state;

            for (const auto& s : states_) {
                if (s.get() == current_state_) {
                    for (const auto& pair : state->get_flags()) {
                        s->set_flag(pair.first, false);
                    }
                }
            }

            break;
        }
    }

    void StateMachine::set_flag(const std::string& state_name,const std::string& flag_name, bool value) {
        for (const auto& state : states_) {
            if (state->get_name() == state_name) {
                state->set_flag(flag_name, value);
            }
        }
    }
}

