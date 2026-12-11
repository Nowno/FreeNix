add_library(Freenix.Hook SHARED hook.cpp)

add_library(minhook STATIC
    MinHook/src/buffer.c
    MinHook/src/hook.c
    MinHook/src/trampoline.c
    MinHook/src/hde/hde64.c
)

target_include_directories(minhook PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/MinHook/include")
target_link_libraries(Freenix.Hook PRIVATE minhook)
