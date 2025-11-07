cmake_minimum_required(VERSION 3.16)

project(collector
    VERSION 0.1
    DESCRIPTION "concatenates and compress files"
    LANGUAGES CXX C
)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_compile_options(-Wall -Wextra -Werror -pedantic)

set(SRC_DIR "src")

file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS
    "${SRC_DIR}/*.cpp"
)
add_executable(${PROJECT_NAME}
    ${SOURCES}
)

if(DEBUG_INFO)
    target_compile_definitions(${PROJECT_NAME} PRIVATE DEBUG_INFO)
endif()

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)

target_include_directories(${PROJECT_NAME} PRIVATE src src/archive src/codec src/filegroups)

target_link_libraries(${PROJECT_NAME} PRIVATE zstd)

include(FetchContent)

FetchContent_Declare(
  blake3
  GIT_REPOSITORY https://github.com/BLAKE3-team/BLAKE3.git
  GIT_TAG        master
)
FetchContent_MakeAvailable(blake3)

set(BLAKE3_SRC
	${blake3_SOURCE_DIR}/c/blake3.c
    ${blake3_SOURCE_DIR}/c/blake3_dispatch.c
    ${blake3_SOURCE_DIR}/c/blake3_portable.c
)

set(BLAKE3_DEFS
	BLAKE3_NO_AVX512
	BLAKE3_NO_SSE2
	BLAKE3_NO_NEON
)

if(USE_SS41_AVX2_SIMD)
	list(APPEND BLAKE3_SRC
	    ${blake3_SOURCE_DIR}/c/blake3_sse41.c
        ${blake3_SOURCE_DIR}/c/blake3_avx2.c
	)
	add_compile_options(-msse4.1 -mavx2)
else()
	list(APPEND BLAKE3_DEFS
		BLAKE3_NO_AVX2
		BLAKE3_NO_SSE41
	)
endif()

add_library(blake3 STATIC
    ${BLAKE3_SRC}
)

target_include_directories(blake3 PUBLIC ${blake3_SOURCE_DIR}/c)
target_link_libraries(${PROJECT_NAME} PRIVATE blake3)

target_compile_definitions(blake3 PRIVATE
	${BLAKE3_DEFS}
)
