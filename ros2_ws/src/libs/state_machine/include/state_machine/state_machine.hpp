#ifndef STATE_MACHINE__STATE_MACHINE_HPP_
#define STATE_MACHINE__STATE_MACHINE_HPP_

#include "state_machine/visibility_control.h"

namespace state_machine
{

class StateMachine
{
public:
  StateMachine();

  virtual ~StateMachine();
};

}  // namespace state_machine

#endif  // STATE_MACHINE__STATE_MACHINE_HPP_
