# CMake generated Testfile for 
# Source directory: C:/Users/Ananda/Documents/GitHub/cppinternetarchive
# Build directory: C:/Users/Ananda/Documents/GitHub/cppinternetarchive/build
# 
# This file includes the relevant testing commands required for 
# testing this directory and lists subdirectories to be tested as well.
add_test([=[test_exceptions]=] "C:/Users/Ananda/Documents/GitHub/cppinternetarchive/build/test_exceptions.exe")
set_tests_properties([=[test_exceptions]=] PROPERTIES  _BACKTRACE_TRIPLES "C:/Users/Ananda/Documents/GitHub/cppinternetarchive/CMakeLists.txt;97;add_test;C:/Users/Ananda/Documents/GitHub/cppinternetarchive/CMakeLists.txt;100;add_ia_test;C:/Users/Ananda/Documents/GitHub/cppinternetarchive/CMakeLists.txt;0;")
add_test([=[test_utils]=] "C:/Users/Ananda/Documents/GitHub/cppinternetarchive/build/test_utils.exe")
set_tests_properties([=[test_utils]=] PROPERTIES  _BACKTRACE_TRIPLES "C:/Users/Ananda/Documents/GitHub/cppinternetarchive/CMakeLists.txt;97;add_test;C:/Users/Ananda/Documents/GitHub/cppinternetarchive/CMakeLists.txt;101;add_ia_test;C:/Users/Ananda/Documents/GitHub/cppinternetarchive/CMakeLists.txt;0;")
add_test([=[test_config]=] "C:/Users/Ananda/Documents/GitHub/cppinternetarchive/build/test_config.exe")
set_tests_properties([=[test_config]=] PROPERTIES  _BACKTRACE_TRIPLES "C:/Users/Ananda/Documents/GitHub/cppinternetarchive/CMakeLists.txt;97;add_test;C:/Users/Ananda/Documents/GitHub/cppinternetarchive/CMakeLists.txt;102;add_ia_test;C:/Users/Ananda/Documents/GitHub/cppinternetarchive/CMakeLists.txt;0;")
add_test([=[test_session]=] "C:/Users/Ananda/Documents/GitHub/cppinternetarchive/build/test_session.exe")
set_tests_properties([=[test_session]=] PROPERTIES  _BACKTRACE_TRIPLES "C:/Users/Ananda/Documents/GitHub/cppinternetarchive/CMakeLists.txt;97;add_test;C:/Users/Ananda/Documents/GitHub/cppinternetarchive/CMakeLists.txt;103;add_ia_test;C:/Users/Ananda/Documents/GitHub/cppinternetarchive/CMakeLists.txt;0;")
add_test([=[test_item]=] "C:/Users/Ananda/Documents/GitHub/cppinternetarchive/build/test_item.exe")
set_tests_properties([=[test_item]=] PROPERTIES  _BACKTRACE_TRIPLES "C:/Users/Ananda/Documents/GitHub/cppinternetarchive/CMakeLists.txt;97;add_test;C:/Users/Ananda/Documents/GitHub/cppinternetarchive/CMakeLists.txt;104;add_ia_test;C:/Users/Ananda/Documents/GitHub/cppinternetarchive/CMakeLists.txt;0;")
add_test([=[test_files]=] "C:/Users/Ananda/Documents/GitHub/cppinternetarchive/build/test_files.exe")
set_tests_properties([=[test_files]=] PROPERTIES  _BACKTRACE_TRIPLES "C:/Users/Ananda/Documents/GitHub/cppinternetarchive/CMakeLists.txt;97;add_test;C:/Users/Ananda/Documents/GitHub/cppinternetarchive/CMakeLists.txt;105;add_ia_test;C:/Users/Ananda/Documents/GitHub/cppinternetarchive/CMakeLists.txt;0;")
add_test([=[test_search]=] "C:/Users/Ananda/Documents/GitHub/cppinternetarchive/build/test_search.exe")
set_tests_properties([=[test_search]=] PROPERTIES  _BACKTRACE_TRIPLES "C:/Users/Ananda/Documents/GitHub/cppinternetarchive/CMakeLists.txt;97;add_test;C:/Users/Ananda/Documents/GitHub/cppinternetarchive/CMakeLists.txt;106;add_ia_test;C:/Users/Ananda/Documents/GitHub/cppinternetarchive/CMakeLists.txt;0;")
add_test([=[test_iarequest]=] "C:/Users/Ananda/Documents/GitHub/cppinternetarchive/build/test_iarequest.exe")
set_tests_properties([=[test_iarequest]=] PROPERTIES  _BACKTRACE_TRIPLES "C:/Users/Ananda/Documents/GitHub/cppinternetarchive/CMakeLists.txt;97;add_test;C:/Users/Ananda/Documents/GitHub/cppinternetarchive/CMakeLists.txt;107;add_ia_test;C:/Users/Ananda/Documents/GitHub/cppinternetarchive/CMakeLists.txt;0;")
add_test([=[test_api]=] "C:/Users/Ananda/Documents/GitHub/cppinternetarchive/build/test_api.exe")
set_tests_properties([=[test_api]=] PROPERTIES  _BACKTRACE_TRIPLES "C:/Users/Ananda/Documents/GitHub/cppinternetarchive/CMakeLists.txt;97;add_test;C:/Users/Ananda/Documents/GitHub/cppinternetarchive/CMakeLists.txt;108;add_ia_test;C:/Users/Ananda/Documents/GitHub/cppinternetarchive/CMakeLists.txt;0;")
subdirs("_deps/cpp-httplib-build")
subdirs("_deps/nlohmann-json-build")
subdirs("_deps/doctest-build")
