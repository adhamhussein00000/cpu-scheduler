cmake_minimum_required(VERSION 3.16)
project(CpuScheduler LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

# ---- Console version (no Qt needed) ----
add_executable(cpu_scheduler cpu_scheduler.cpp)

# ---- GUI version (Qt6 or Qt5, built only if Qt is installed) ----
find_package(Qt6 COMPONENTS Widgets QUIET)
if(Qt6_FOUND)
  set(QT_WIDGETS Qt6::Widgets)
else()
  find_package(Qt5 COMPONENTS Widgets QUIET)
  if(Qt5_FOUND)
    set(QT_WIDGETS Qt5::Widgets)
  endif()
endif()

if(QT_WIDGETS)
  add_executable(cpu_scheduler_gui main_gui.cpp scheduler.h)
  target_link_libraries(cpu_scheduler_gui PRIVATE ${QT_WIDGETS})
else()
  message(STATUS "Qt not found - building only the console version (cpu_scheduler)")
endif()
