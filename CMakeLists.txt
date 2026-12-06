cmake_minimum_required(VERSION 3.20)
project(ml_kem_512_poc C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

find_package(OpenSSL 3.5 REQUIRED COMPONENTS Crypto)

set(MLKEM_DIR "${CMAKE_CURRENT_SOURCE_DIR}/external/mlkem-native/mlkem")
if(NOT EXISTS "${MLKEM_DIR}/mlkem_native.c" OR NOT EXISTS "${MLKEM_DIR}/mlkem_native.h")
  message(FATAL_ERROR "mlkem-native source is missing from external/mlkem-native/mlkem")
endif()

add_library(mlkem_native_512 STATIC "${MLKEM_DIR}/mlkem_native.c")
target_include_directories(mlkem_native_512 PUBLIC "${MLKEM_DIR}")
target_compile_definitions(mlkem_native_512 PUBLIC
  MLK_CONFIG_PARAMETER_SET=512
  MLK_CONFIG_NAMESPACE_PREFIX=mlkem
)

add_library(poc_common STATIC src/common/file_io.c src/common/timing.c)
target_include_directories(poc_common PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")

add_executable(mlkem_client src/client/mlkem_client.c src/client/randombytes.c)
target_link_libraries(mlkem_client PRIVATE mlkem_native_512 poc_common)

add_executable(mlkem_server src/server/mlkem_server.c)
target_link_libraries(mlkem_server PRIVATE poc_common OpenSSL::Crypto)

foreach(target mlkem_native_512 poc_common mlkem_client mlkem_server)
  target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
endforeach()
