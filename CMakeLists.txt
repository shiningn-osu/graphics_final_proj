cmake_minimum_required(VERSION 3.10)
project(color2gray CXX)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(color2gray main.cpp image_io.cpp images.h amy_colors.h)

if(MSVC)
  # sprintf/fopen "unsafe" warnings, and M_PI from <math.h>
  target_compile_definitions(color2gray PRIVATE _CRT_SECURE_NO_WARNINGS _USE_MATH_DEFINES)
  set_property(DIRECTORY PROPERTY VS_STARTUP_PROJECT color2gray)
endif()

# Run from the project folder so images/input and images/output are found
# when you see press F5 in Visual Studio.
set_property(TARGET color2gray PROPERTY VS_DEBUGGER_WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")
