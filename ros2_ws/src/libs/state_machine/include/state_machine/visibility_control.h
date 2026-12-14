#ifndef STATE_MACHINE__VISIBILITY_CONTROL_H_
#define STATE_MACHINE__VISIBILITY_CONTROL_H_

// This logic was borrowed (then namespaced) from the examples on the gcc wiki:
//     https://gcc.gnu.org/wiki/Visibility

#if defined _WIN32 || defined __CYGWIN__
  #ifdef __GNUC__
    #define STATE_MACHINE_EXPORT __attribute__ ((dllexport))
    #define STATE_MACHINE_IMPORT __attribute__ ((dllimport))
  #else
    #define STATE_MACHINE_EXPORT __declspec(dllexport)
    #define STATE_MACHINE_IMPORT __declspec(dllimport)
  #endif
  #ifdef STATE_MACHINE_BUILDING_LIBRARY
    #define STATE_MACHINE_PUBLIC STATE_MACHINE_EXPORT
  #else
    #define STATE_MACHINE_PUBLIC STATE_MACHINE_IMPORT
  #endif
  #define STATE_MACHINE_PUBLIC_TYPE STATE_MACHINE_PUBLIC
  #define STATE_MACHINE_LOCAL
#else
  #define STATE_MACHINE_EXPORT __attribute__ ((visibility("default")))
  #define STATE_MACHINE_IMPORT
  #if __GNUC__ >= 4
    #define STATE_MACHINE_PUBLIC __attribute__ ((visibility("default")))
    #define STATE_MACHINE_LOCAL  __attribute__ ((visibility("hidden")))
  #else
    #define STATE_MACHINE_PUBLIC
    #define STATE_MACHINE_LOCAL
  #endif
  #define STATE_MACHINE_PUBLIC_TYPE
#endif

#endif  // STATE_MACHINE__VISIBILITY_CONTROL_H_
