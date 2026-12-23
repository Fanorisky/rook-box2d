cmake_minimum_required(VERSION 3.20)
project(rook_box2d VERSION 1.0.0 LANGUAGES C CXX)
find_package(RookPlugin CONFIG REQUIRED)
option(ROOK_LINK_STATIC "Build the static registration entry" OFF)
if(ROOK_LINK_STATIC)
    add_library(box2d STATIC)
    target_compile_definitions(box2d PRIVATE ROOK_PLUGIN_STATIC)
else()
    if(ANDROID OR EMSCRIPTEN)
        message(FATAL_ERROR "Use -DROOK_LINK_STATIC=ON on Android and Web")
    endif()
    add_library(box2d SHARED)
endif()
target_sources(box2d PRIVATE
    native/physics.cpp
    native/vendor/box2d/src/aabb.c
    native/vendor/box2d/src/arena_allocator.c
    native/vendor/box2d/src/array.c
    native/vendor/box2d/src/bitset.c
    native/vendor/box2d/src/body.c
    native/vendor/box2d/src/broad_phase.c
    native/vendor/box2d/src/constraint_graph.c
    native/vendor/box2d/src/contact.c
    native/vendor/box2d/src/contact_solver.c
    native/vendor/box2d/src/core.c
    native/vendor/box2d/src/distance.c
    native/vendor/box2d/src/distance_joint.c
    native/vendor/box2d/src/dynamic_tree.c
    native/vendor/box2d/src/geometry.c
    native/vendor/box2d/src/hull.c
    native/vendor/box2d/src/id_pool.c
    native/vendor/box2d/src/island.c
    native/vendor/box2d/src/joint.c
    native/vendor/box2d/src/manifold.c
    native/vendor/box2d/src/math_functions.c
    native/vendor/box2d/src/motor_joint.c
    native/vendor/box2d/src/mouse_joint.c
    native/vendor/box2d/src/mover.c
    native/vendor/box2d/src/prismatic_joint.c
    native/vendor/box2d/src/revolute_joint.c
    native/vendor/box2d/src/sensor.c
    native/vendor/box2d/src/shape.c
    native/vendor/box2d/src/solver.c
    native/vendor/box2d/src/solver_set.c
    native/vendor/box2d/src/table.c
    native/vendor/box2d/src/timer.c
    native/vendor/box2d/src/types.c
    native/vendor/box2d/src/weld_joint.c
    native/vendor/box2d/src/wheel_joint.c
    native/vendor/box2d/src/world.c)
target_link_libraries(box2d PRIVATE RookPlugin::Headers)
target_compile_features(box2d PRIVATE c_std_17 cxx_std_20)
target_include_directories(box2d PRIVATE native/vendor/box2d/include native/vendor/box2d/src)
target_compile_definitions(box2d PRIVATE BOX2D_DISABLE_SIMD)
if(UNIX AND NOT APPLE AND NOT EMSCRIPTEN)
    target_link_libraries(box2d PRIVATE m ${CMAKE_DL_LIBS})
endif()
set_target_properties(box2d PROPERTIES PREFIX "" POSITION_INDEPENDENT_CODE ON
    C_VISIBILITY_PRESET hidden CXX_VISIBILITY_PRESET hidden VISIBILITY_INLINES_HIDDEN ON)
install(TARGETS box2d ARCHIVE DESTINATION lib LIBRARY DESTINATION lib RUNTIME DESTINATION bin)
install(FILES LICENSE README.md rook.json NOTICE.md DESTINATION share/rook-box2d)
install(FILES native/vendor/box2d/LICENSE DESTINATION share/rook-box2d RENAME LICENSE-Box2D)
