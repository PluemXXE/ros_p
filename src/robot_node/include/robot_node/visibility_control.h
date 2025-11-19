#ifndef ROBOT_NODE__VISIBILITY_CONTROL_H_
#define ROBOT_NODE__VISIBILITY_CONTROL_H_

// This logic was borrowed (then namespaced) from the examples on the gcc wiki:
//     https://gcc.gnu.org/wiki/Visibility

#if defined _WIN32 || defined __CYGWIN__
  #ifdef __GNUC__
    #define ROBOT_NODE_EXPORT __attribute__ ((dllexport))
    #define ROBOT_NODE_IMPORT __attribute__ ((dllimport))
  #else
    #define ROBOT_NODE_EXPORT __declspec(dllexport)
    #define ROBOT_NODE_IMPORT __declspec(dllimport)
  #endif
  #ifdef ROBOT_NODE_BUILDING_DLL
    #define ROBOT_NODE_PUBLIC ROBOT_NODE_EXPORT
  #else
    #define ROBOT_NODE_PUBLIC ROBOT_NODE_IMPORT
  #endif
  #define ROBOT_NODE_PUBLIC_TYPE ROBOT_NODE_PUBLIC
  #define ROBOT_NODE_LOCAL
#else
  #define ROBOT_NODE_EXPORT __attribute__ ((visibility("default")))
  #define ROBOT_NODE_IMPORT
  #if __GNUC__ >= 4
    #define ROBOT_NODE_PUBLIC __attribute__ ((visibility("default")))
    #define ROBOT_NODE_LOCAL  __attribute__ ((visibility("hidden")))
  #else
    #define ROBOT_NODE_PUBLIC
    #define ROBOT_NODE_LOCAL
  #endif
  #define ROBOT_NODE_PUBLIC_TYPE
#endif

#endif  // ROBOT_NODE__VISIBILITY_CONTROL_H_