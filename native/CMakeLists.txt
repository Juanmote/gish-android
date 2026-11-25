cmake_minimum_required(VERSION 3.18)
project(FreeGishAndroid C CXX)

set(DEPS ${CMAKE_SOURCE_DIR}/../deps)
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
set(BUILD_TESTING OFF CACHE BOOL "" FORCE)

# ---------- SDL2 (shared) ----------
set(SDL_SHARED ON CACHE BOOL "" FORCE)
set(SDL_STATIC OFF CACHE BOOL "" FORCE)
set(SDL_TEST OFF CACHE BOOL "" FORCE)
add_subdirectory(${DEPS}/SDL2 sdl2)

# ---------- OpenAL Soft (shared) ----------
set(LIBTYPE SHARED CACHE STRING "" FORCE)
set(ALSOFT_UTILS OFF CACHE BOOL "" FORCE)
set(ALSOFT_EXAMPLES OFF CACHE BOOL "" FORCE)
set(ALSOFT_TESTS OFF CACHE BOOL "" FORCE)
set(ALSOFT_INSTALL OFF CACHE BOOL "" FORCE)
set(ALSOFT_BACKEND_OBOE OFF CACHE BOOL "" FORCE)
set(ALSOFT_NO_CONFIG_UTIL ON CACHE BOOL "" FORCE)
add_subdirectory(${DEPS}/openal-soft openal)

# ---------- Ogg / Vorbis (static) ----------
set(INSTALL_DOCS OFF CACHE BOOL "" FORCE)
add_subdirectory(${DEPS}/ogg ogg)
add_subdirectory(${DEPS}/vorbis vorbis)

# ---------- libpng (static) ----------
set(PNG_SHARED OFF CACHE BOOL "" FORCE)
set(PNG_STATIC ON CACHE BOOL "" FORCE)
set(PNG_TESTS OFF CACHE BOOL "" FORCE)
set(PNG_TOOLS OFF CACHE BOOL "" FORCE)
set(PNG_EXECUTABLES OFF CACHE BOOL "" FORCE)
set(SKIP_INSTALL_ALL ON CACHE BOOL "" FORCE)
add_subdirectory(${DEPS}/libpng png)

# ---------- GL4ES (static, desktop GL -> GLES2) ----------
file(GLOB GL4ES_SRC
    ${DEPS}/gl4es/src/gl/*.c
    ${DEPS}/gl4es/src/gl/wrap/*.c
    ${DEPS}/gl4es/src/gl/math/*.c
    ${DEPS}/gl4es/src/glx/hardext.c
    ${DEPS}/gl4es/src/glx/glx.c
    ${DEPS}/gl4es/src/glx/lookup.c
    ${DEPS}/gl4es/src/glx/gbm.c
    ${DEPS}/gl4es/src/glx/streaming.c)
add_library(gl4es STATIC ${GL4ES_SRC})
target_include_directories(gl4es PUBLIC ${DEPS}/gl4es/include)
target_compile_definitions(gl4es PRIVATE NOX11 NO_GBM DEFAULT_ES=2 STATICLIB NO_INIT_CONSTRUCTOR ANDROID)
target_compile_options(gl4es PRIVATE -std=gnu99 -funwind-tables -O3 -fvisibility=hidden
    -Wno-typedef-redefinition -Wno-dangling-else -Wno-implicit-function-declaration -Wno-int-conversion -Wno-incompatible-pointer-types)

# ---------- Free Gish engine -> libmain.so ----------
file(GLOB_RECURSE GISH_SRC ${CMAKE_SOURCE_DIR}/freegish/*.c)
add_library(main SHARED ${GISH_SRC} android_glue.c android_assets.c)
target_include_directories(main PRIVATE
    ${CMAKE_SOURCE_DIR}/freegish
    ${CMAKE_SOURCE_DIR}
    ${DEPS}/SDL2/include
    ${DEPS}/openal-soft/include
    ${DEPS}/gl4es/include
    ${DEPS}/vorbis/include
    ${DEPS}/ogg/include
    ${CMAKE_BINARY_DIR}/ogg/include
    ${DEPS}/libpng
    ${CMAKE_BINARY_DIR}/png)
target_compile_definitions(main PRIVATE GISH_ANDROID GL4ES)
target_compile_options(main PRIVATE -O2 -fno-omit-frame-pointer -fno-strict-aliasing -Werror=implicit-function-declaration -Werror=int-conversion -Werror=int-to-pointer-cast -Werror=pointer-to-int-cast -Wno-incompatible-pointer-types-discards-qualifiers)
target_link_libraries(main SDL2 OpenAL vorbisfile vorbis ogg png_static gl4es z m log android)
