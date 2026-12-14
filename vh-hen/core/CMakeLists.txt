cmake_minimum_required(VERSION 3.16)
project(vh_hen_safety_core VERSION 0.5.0 LANGUAGES C CXX)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(VH_ENABLE_OPENSSL_ED25519 "Enable the audited OpenSSL Ed25519 verifier when available" ON)

add_library(vh_safety_core
    src/firmware.cpp
    src/provider_stub.c
    src/service_manager.cpp
    src/service_control.cpp
    src/service_control_c.cpp
    src/event_log.cpp
    src/runtime_status.cpp
    src/runtime_diagnostics.cpp
    src/network_status.cpp
    src/system_diagnostics.cpp
    src/feature_gate.cpp
    src/runtime.cpp
    src/module_manifest.cpp
    src/manifest_parser.cpp
    src/signed_manifest.cpp
    src/signed_module.cpp
    src/signed_module_stream.cpp
    src/sha256.cpp
    src/stream_hash.cpp
    src/signature_policy.cpp
)
target_include_directories(vh_safety_core PUBLIC include)
target_compile_options(vh_safety_core PRIVATE -Wall -Wextra -Wpedantic -Werror)

if(VH_ENABLE_OPENSSL_ED25519)
    find_package(OpenSSL 1.1.1 QUIET COMPONENTS Crypto)
    if(OpenSSL_FOUND)
        target_sources(vh_safety_core PRIVATE src/openssl_ed25519.cpp)
        target_link_libraries(vh_safety_core PUBLIC OpenSSL::Crypto)
        target_compile_definitions(vh_safety_core PUBLIC VH_HAS_OPENSSL_ED25519=1)
        message(STATUS "VH Ed25519 verifier: OpenSSL ${OPENSSL_VERSION}")
    else()
        message(STATUS "OpenSSL Crypto not found; Ed25519 verification backend remains unavailable")
    endif()
endif()

add_executable(vh_core_tests tests/core_tests.cpp)
target_link_libraries(vh_core_tests PRIVATE vh_safety_core)
target_compile_options(vh_core_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)

add_executable(vh_manifest_parser_tests tests/manifest_parser_tests.cpp)
target_link_libraries(vh_manifest_parser_tests PRIVATE vh_safety_core)
target_compile_options(vh_manifest_parser_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)

add_executable(vh_signed_module_stream_tests tests/signed_module_stream_tests.cpp)
target_link_libraries(vh_signed_module_stream_tests PRIVATE vh_safety_core)
target_compile_options(vh_signed_module_stream_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)

add_executable(vh_signed_module_tests tests/signed_module_tests.cpp)
target_link_libraries(vh_signed_module_tests PRIVATE vh_safety_core)
target_compile_options(vh_signed_module_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)

add_executable(vh_signed_manifest_tests tests/signed_manifest_tests.cpp)
target_link_libraries(vh_signed_manifest_tests PRIVATE vh_safety_core)
target_compile_options(vh_signed_manifest_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)

add_executable(vh_signature_policy_tests tests/signature_policy_tests.cpp)
target_link_libraries(vh_signature_policy_tests PRIVATE vh_safety_core)
target_compile_options(vh_signature_policy_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)

if(OpenSSL_FOUND AND VH_ENABLE_OPENSSL_ED25519)
    add_executable(vh_openssl_ed25519_tests tests/openssl_ed25519_tests.cpp)
    target_link_libraries(vh_openssl_ed25519_tests PRIVATE vh_safety_core OpenSSL::Crypto)
    target_compile_options(vh_openssl_ed25519_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()

add_executable(vh_abi_header_smoke tests/abi_header_smoke.c)
add_executable(vh_provider_tests tests/provider_tests.c src/provider_stub.c)
add_executable(vh_service_manager_tests tests/service_manager_tests.cpp src/service_manager.cpp src/event_log.cpp)
add_executable(vh_service_control_tests tests/service_control_tests.cpp src/service_control.cpp src/service_manager.cpp src/event_log.cpp)
add_executable(vh_service_control_c_tests tests/service_control_c_tests.c tests/service_control_c_fixture.cpp src/service_control_c.cpp src/service_control.cpp src/service_manager.cpp src/event_log.cpp)
add_executable(vh_event_log_tests tests/event_log_tests.cpp src/event_log.cpp)
add_executable(vh_runtime_status_tests tests/runtime_status_tests.cpp src/runtime_status.cpp src/service_manager.cpp src/event_log.cpp)
add_executable(vh_runtime_diagnostics_tests tests/runtime_diagnostics_tests.cpp src/runtime_diagnostics.cpp)
add_executable(vh_network_status_tests tests/network_status_tests.cpp src/network_status.cpp)
add_executable(vh_system_diagnostics_tests tests/system_diagnostics_tests.cpp src/system_diagnostics.cpp src/runtime_diagnostics.cpp src/runtime_status.cpp src/service_manager.cpp src/event_log.cpp src/network_status.cpp)
target_include_directories(vh_service_manager_tests PRIVATE include)
target_include_directories(vh_service_control_tests PRIVATE include)
target_include_directories(vh_service_control_c_tests PRIVATE include)
target_include_directories(vh_event_log_tests PRIVATE include)
target_include_directories(vh_runtime_status_tests PRIVATE include)
target_include_directories(vh_runtime_diagnostics_tests PRIVATE include)
target_include_directories(vh_network_status_tests PRIVATE include)
target_include_directories(vh_system_diagnostics_tests PRIVATE include)
target_compile_options(vh_event_log_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)
target_compile_options(vh_runtime_status_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)
target_compile_options(vh_runtime_diagnostics_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)
target_compile_options(vh_network_status_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)
target_compile_options(vh_system_diagnostics_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)
target_compile_options(vh_service_manager_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)
target_compile_options(vh_service_control_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)
target_compile_options(vh_service_control_c_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)
target_include_directories(vh_provider_tests PRIVATE include)
target_compile_options(vh_provider_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)
target_include_directories(vh_abi_header_smoke PRIVATE include)
target_compile_options(vh_abi_header_smoke PRIVATE -Wall -Wextra -Wpedantic -Werror)

enable_testing()
add_test(NAME vh_core_tests COMMAND vh_core_tests)
add_test(NAME vh_signature_policy_tests COMMAND vh_signature_policy_tests)
add_test(NAME vh_manifest_parser_tests COMMAND vh_manifest_parser_tests)
add_test(NAME vh_signed_manifest_tests COMMAND vh_signed_manifest_tests)
add_test(NAME vh_signed_module_tests COMMAND vh_signed_module_tests)
add_test(NAME vh_signed_module_stream_tests COMMAND vh_signed_module_stream_tests)
if(OpenSSL_FOUND AND VH_ENABLE_OPENSSL_ED25519)
    add_test(NAME vh_openssl_ed25519_tests COMMAND vh_openssl_ed25519_tests)
endif()
add_test(NAME vh_abi_header_smoke COMMAND vh_abi_header_smoke)
add_test(NAME vh_provider_tests COMMAND vh_provider_tests)
add_test(NAME vh_service_manager_tests COMMAND vh_service_manager_tests)
add_test(NAME vh_service_control_tests COMMAND vh_service_control_tests)
add_test(NAME vh_service_control_c_tests COMMAND vh_service_control_c_tests)
add_test(NAME vh_event_log_tests COMMAND vh_event_log_tests)
add_test(NAME vh_runtime_status_tests COMMAND vh_runtime_status_tests)
add_test(NAME vh_runtime_diagnostics_tests COMMAND vh_runtime_diagnostics_tests)
add_test(NAME vh_network_status_tests COMMAND vh_network_status_tests)
add_test(NAME vh_system_diagnostics_tests COMMAND vh_system_diagnostics_tests)
