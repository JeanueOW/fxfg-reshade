add_executable(core_tests main.cpp)
target_link_libraries(core_tests PRIVATE fxfg_core)
add_test(NAME core_tests COMMAND core_tests)

add_executable(core_lifetime lifetime.cpp)
target_link_libraries(core_lifetime PRIVATE fxfg_core user32)
add_test(NAME core_lifetime COMMAND core_lifetime)

add_executable(present_tests present.cpp ../../src/addon/config.cpp ../../src/addon/language.cpp)
target_link_libraries(present_tests PRIVATE fxfg_core advapi32)
add_test(NAME present_tests COMMAND present_tests)

add_executable(session_tests session.cpp ../../src/addon/config.cpp ../../src/hook/common.cpp
    ../../src/present/session.cpp ../../src/present/engine.cpp ../../src/present/output.cpp)
target_link_libraries(session_tests PRIVATE fxfg_core minhook user32 avrt dwmapi)
add_test(NAME session_tests COMMAND session_tests)
