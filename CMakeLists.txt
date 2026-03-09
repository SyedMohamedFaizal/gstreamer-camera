cmake_minimum_required(VERSION 3.21)
project(VikraDeepCamDesktop VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS Quick Qml Multimedia)

qt_standard_project_setup()

qt_add_executable(VikraDeepCamDesktop
  src/main.cpp
  src/StreamBackend.cpp
  src/StreamBackend.h
  qml/qml.qrc
)

target_link_libraries(VikraDeepCamDesktop
  PRIVATE
    Qt6::Quick
    Qt6::Qml
    Qt6::Multimedia
)

set_target_properties(VikraDeepCamDesktop PROPERTIES
  WIN32_EXECUTABLE TRUE
)

install(TARGETS VikraDeepCamDesktop
  RUNTIME DESTINATION bin
)
