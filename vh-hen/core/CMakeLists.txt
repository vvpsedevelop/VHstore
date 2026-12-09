cmake_minimum_required(VERSION 3.16)
project(vh_hen_safety_core VERSION 0.5.0 LANGUAGES C CXX)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(vh_safety_core
    src/firmware.cpp
    src/feature_gate.cpp
    src/runtime.cpp
    src/module_manifest.cpp
    src/sha256.cpp
    src/stream_hash.cpp
    src/signature_policy.cpp
)
target_include_directories(vh_safety_core PUBLIC include)
target_compile_options(vh_safety_core PRIVATE -Wall -Wextra -Wpedantic -Werror)

add_executable(vh_core_tests tests/core_tests.cpp)
target_link_libraries(vh_core_tests PRIVATE vh_safety_core)
target_compile_options(vh_core_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)

add_executable(vh_signature_policy_tests tests/signature_policy_tests.cpp)
target_link_libraries(vh_signature_policy_tests PRIVATE vh_safety_core)
target_compile_options(vh_signature_policy_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)

add_executable(vh_abi_header_smoke tests/abi_header_smoke.c)
target_include_directories(vh_abi_header_smoke PRIVATE include)
target_compile_options(vh_abi_header_smoke PRIVATE -Wall -Wextra -Wpedantic -Werror)

enable_testing()
add_test(NAME vh_core_tests COMMAND vh_core_tests)
add_test(NAME vh_signature_policy_tests COMMAND vh_signature_policy_tests)
add_test(NAME vh_abi_header_smoke COMMAND vh_abi_header_smoke)
