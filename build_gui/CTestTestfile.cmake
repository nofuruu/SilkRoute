# CMake generated Testfile for 
# Source directory: /home/nofuruu/Projects/silkroute
# Build directory: /home/nofuruu/Projects/silkroute/build_gui
# 
# This file includes the relevant testing commands required for 
# testing this directory and lists subdirectories to be tested as well.
add_test(silkroute_tests "/home/nofuruu/Projects/silkroute/build_gui/silkroute_tests")
set_tests_properties(silkroute_tests PROPERTIES  _CMAKE_TEST_BUILD_DEPENDS "/home/nofuruu/Projects/silkroute/build_gui/silkroute_tests" _BACKTRACE_TRIPLES "/home/nofuruu/Projects/silkroute/CMakeLists.txt;46;add_test;/home/nofuruu/Projects/silkroute/CMakeLists.txt;0;")
subdirs("_deps/catch2-build")
subdirs("_deps/glfw-build")
subdirs("_deps/glad-build")
