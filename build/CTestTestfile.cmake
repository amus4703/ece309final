# CMake generated Testfile for 
# Source directory: /mnt/c/Users/imayo/Documents/GitHub/ece309final
# Build directory: /mnt/c/Users/imayo/Documents/GitHub/ece309final/build
# 
# This file includes the relevant testing commands required for 
# testing this directory and lists subdirectories to be tested as well.
add_test(p2_regression "/mnt/c/Users/imayo/Documents/GitHub/ece309final/build/test_p2")
set_tests_properties(p2_regression PROPERTIES  WORKING_DIRECTORY "/mnt/c/Users/imayo/Documents/GitHub/ece309final/build" _BACKTRACE_TRIPLES "/mnt/c/Users/imayo/Documents/GitHub/ece309final/CMakeLists.txt;117;add_test;/mnt/c/Users/imayo/Documents/GitHub/ece309final/CMakeLists.txt;0;")
add_test(p3_tool_loop "/mnt/c/Users/imayo/Documents/GitHub/ece309final/build/test_loop")
set_tests_properties(p3_tool_loop PROPERTIES  WORKING_DIRECTORY "/mnt/c/Users/imayo/Documents/GitHub/ece309final/build" _BACKTRACE_TRIPLES "/mnt/c/Users/imayo/Documents/GitHub/ece309final/CMakeLists.txt;121;add_test;/mnt/c/Users/imayo/Documents/GitHub/ece309final/CMakeLists.txt;0;")
add_test(final "/mnt/c/Users/imayo/Documents/GitHub/ece309final/build/test_final")
set_tests_properties(final PROPERTIES  WORKING_DIRECTORY "/mnt/c/Users/imayo/Documents/GitHub/ece309final/build" _BACKTRACE_TRIPLES "/mnt/c/Users/imayo/Documents/GitHub/ece309final/CMakeLists.txt;125;add_test;/mnt/c/Users/imayo/Documents/GitHub/ece309final/CMakeLists.txt;0;")
add_test(e2e "bash" "/mnt/c/Users/imayo/Documents/GitHub/ece309final/tests/e2e/run_e2e.sh" "/mnt/c/Users/imayo/Documents/GitHub/ece309final/build/miniharness")
set_tests_properties(e2e PROPERTIES  WORKING_DIRECTORY "/mnt/c/Users/imayo/Documents/GitHub/ece309final" _BACKTRACE_TRIPLES "/mnt/c/Users/imayo/Documents/GitHub/ece309final/CMakeLists.txt;144;add_test;/mnt/c/Users/imayo/Documents/GitHub/ece309final/CMakeLists.txt;0;")
