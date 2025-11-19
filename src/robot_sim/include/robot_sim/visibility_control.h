#ifndef ROBOT_SIM__VISIBILITY_CONTROL_H_
#define ROBOT_SIM__VISIBILITY_CONTROL_H_

// Этот код основан на CMAKE_SHARED_LIBRARY_CXX_FLAGS
#if defined _WIN32 || defined __CYGWIN__
  #ifdef __GNUC__
    #define ROBOT_SIM_EXPORT __attribute__ ((dllexport))
    #define ROBOT_SIM_IMPORT __attribute__ ((dllimport))
  #else
    #define ROBOT_SIM_EXPORT __declspec(dllexport)
    #define ROBOT_SIM_IMPORT __declspec(dllimport)
  #endif
  #ifdef ROBOT_SIM_BUILDING_DLL
    #define ROBOT_SIM_PUBLIC ROBOT_SIM_EXPORT
  #else
    #define ROBOT_SIM_PUBLIC ROBOT_SIM_IMPORT
  #endif
  #define ROBOT_SIM_PUBLIC_TYPE ROBOT_SIM_PUBLIC
  #define ROBOT_SIM_LOCAL
#else
  #define ROBOT_SIM_EXPORT __attribute__ ((visibility("default")))
  #define ROBOT_SIM_IMPORT
  #if __GNUC__ >= 4
    #define ROBOT_SIM_PUBLIC __attribute__ ((visibility("default")))
    #define ROBOT_SIM_LOCAL  __attribute__ ((visibility("hidden")))
  #else
    #define ROBOT_SIM_PUBLIC
    #define ROBOT_SIM_LOCAL
  #endif
  #define ROBOT_SIM_PUBLIC_TYPE
#endif

#endif  // ROBOT_SIM__VISIBILITY_CONTROL_H_