cmake_minimum_required(VERSION 3.5)
project(ArticulusAssignment CXX)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

find_package(OpenGL REQUIRED)
find_package(GLUT REQUIRED)

set(MATH_SRC Common/GeometryUtils.cpp Common/GridModel.cpp Common/CircleRasterizer.cpp
             Common/CircleFitter.cpp Common/EllipseFitter.cpp)
set(UI_SRC Common/Canvas.cpp Common/GridCanvas.cpp Common/CoordinateMapper.cpp
           Common/GridModel.cpp Common/GeometryUtils.cpp)

add_executable(Problem1 Problem1_CircleRasterization/main.cpp Problem1_CircleRasterization/MyCanvas.cpp
               ${UI_SRC} Common/CircleRasterizer.cpp)
add_executable(Problem2 Problem2_BestFitCircle/main.cpp Problem2_BestFitCircle/MyCanvas.cpp
               ${UI_SRC} Common/CircleFitter.cpp Common/EllipseFitter.cpp)
add_executable(UnitTests Tests/UnitTests.cpp ${MATH_SRC})

foreach(t Problem1 Problem2)
  target_include_directories(${t} PRIVATE Common)
  target_link_libraries(${t} OpenGL::GL OpenGL::GLU GLUT::GLUT)
endforeach()
target_include_directories(Problem1 PRIVATE Problem1_CircleRasterization)
target_include_directories(Problem2 PRIVATE Problem2_BestFitCircle)

enable_testing()
add_test(NAME UnitTests COMMAND UnitTests)
