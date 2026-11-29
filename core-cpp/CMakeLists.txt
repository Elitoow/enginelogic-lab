cmake_minimum_required(VERSION 3.20)
project(PaviECUCore LANGUAGES C CXX)

add_library(pavi_ecu_shared_core STATIC
    ../shared-core/src/pavi_ecu_shared_core.c
)
target_include_directories(pavi_ecu_shared_core PUBLIC
    ../shared-core/include
)
target_compile_features(pavi_ecu_shared_core PUBLIC c_std_99)

add_library(pavi_ecu_core STATIC src/pavi_ecu_core.cpp)
target_include_directories(pavi_ecu_core PUBLIC include ../shared-core/include)
target_compile_features(pavi_ecu_core PUBLIC cxx_std_17)
target_link_libraries(pavi_ecu_core PUBLIC pavi_ecu_shared_core)

add_executable(pavi_ecu_core_tests tests/test_core.cpp)
target_link_libraries(pavi_ecu_core_tests PRIVATE pavi_ecu_core)
add_executable(pavi_ecu_numeric_integrity_tests ../tests/test_numeric_integrity.c)
target_link_libraries(pavi_ecu_numeric_integrity_tests PRIVATE pavi_ecu_shared_core)
target_compile_features(pavi_ecu_numeric_integrity_tests PRIVATE c_std_99)

add_executable(pavi_ecu_numeric_wrapper_tests tests/test_numeric_wrapper.cpp)
target_link_libraries(pavi_ecu_numeric_wrapper_tests PRIVATE pavi_ecu_core)
add_executable(pavi_ecu_wasm_bridge_tests
    ../web-experience/src/pavi_ecu_experience_wasm.c
    ../tests/test_wasm_bridge.c
)
target_link_libraries(pavi_ecu_wasm_bridge_tests PRIVATE pavi_ecu_shared_core)
target_compile_features(pavi_ecu_wasm_bridge_tests PRIVATE c_std_99)

if(MSVC)
    target_compile_options(pavi_ecu_shared_core PRIVATE /W4 /WX)
    target_compile_options(pavi_ecu_core PRIVATE /W4 /WX)
    target_compile_options(pavi_ecu_core_tests PRIVATE /W4 /WX)
    target_compile_options(pavi_ecu_numeric_integrity_tests PRIVATE /W4 /WX)
    target_compile_options(pavi_ecu_numeric_wrapper_tests PRIVATE /W4 /WX)
    target_compile_options(pavi_ecu_wasm_bridge_tests PRIVATE /W4 /WX)
else()
    target_compile_options(pavi_ecu_shared_core PRIVATE -Wall -Wextra -Wpedantic -Werror)
    target_compile_options(pavi_ecu_core PRIVATE -Wall -Wextra -Wpedantic -Werror)
    target_compile_options(pavi_ecu_core_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)
    target_compile_options(pavi_ecu_numeric_integrity_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)
    target_compile_options(pavi_ecu_numeric_wrapper_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)
    target_compile_options(pavi_ecu_wasm_bridge_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()

enable_testing()
add_test(NAME pavi_ecu_core_tests COMMAND pavi_ecu_core_tests)
add_test(NAME pavi_ecu_numeric_integrity_tests COMMAND pavi_ecu_numeric_integrity_tests "${CMAKE_CURRENT_LIST_DIR}/../tests/numeric_vectors.csv")
add_test(NAME pavi_ecu_numeric_wrapper_tests COMMAND pavi_ecu_numeric_wrapper_tests)
add_test(NAME pavi_ecu_wasm_bridge_tests COMMAND pavi_ecu_wasm_bridge_tests "${CMAKE_CURRENT_LIST_DIR}/../tests/numeric_vectors.csv")




add_executable(pavi_ecu_numeric_wrapper_matrix_tests ../tests/test_numeric_wrapper_matrix.cpp)
target_link_libraries(pavi_ecu_numeric_wrapper_matrix_tests PRIVATE pavi_ecu_core)
target_compile_features(pavi_ecu_numeric_wrapper_matrix_tests PRIVATE cxx_std_17)
if(MSVC)
    target_compile_options(pavi_ecu_numeric_wrapper_matrix_tests PRIVATE /W4 /WX)
else()
    target_compile_options(pavi_ecu_numeric_wrapper_matrix_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()
add_test(NAME pavi_ecu_numeric_wrapper_matrix_tests COMMAND pavi_ecu_numeric_wrapper_matrix_tests "${CMAKE_CURRENT_LIST_DIR}/../tests/numeric_vectors.csv")
