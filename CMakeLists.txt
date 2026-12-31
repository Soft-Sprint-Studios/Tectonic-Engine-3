cmake_minimum_required(VERSION 3.20)
project(TectonicEngine3)

if(NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
    message(FATAL_ERROR "Tectonic Engine 3 only supports 64-bit builds.")
endif()

if(MSVC)
    add_compile_options(/we4013 /MP)
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ---- PATHS ----
set(SDL3_PATH ${CMAKE_SOURCE_DIR}/libs/SDL3-3.4.4)
set(SDL_TTF_PATH ${CMAKE_SOURCE_DIR}/libs/SDL3_ttf-3.2.0)
set(GLM_PATH ${CMAKE_SOURCE_DIR}/libs/GLM)
set(STB_IMAGE_PATH ${CMAKE_SOURCE_DIR}/libs/stb_image)
set(GLAD_PATH ${CMAKE_SOURCE_DIR}/libs/glad)
set(BOX3D_PATH ${CMAKE_SOURCE_DIR}/libs/box3d)
set(CGLTF_PATH ${CMAKE_SOURCE_DIR}/libs/cgltf)
set(MINIAUDIO_PATH ${CMAKE_SOURCE_DIR}/libs/miniaudio)
set(DISCORDRPC_PATH ${CMAKE_SOURCE_DIR}/libs/DiscordRPC)
set(PLMPEG_PATH ${CMAKE_SOURCE_DIR}/libs/pl_mpeg)
set(MINISPEC_PATH ${CMAKE_SOURCE_DIR}/libs/minispec)
set(MINIZ_PATH ${CMAKE_SOURCE_DIR}/libs/miniz)
set(XATLAS_PATH ${CMAKE_SOURCE_DIR}/libs/xatlas)
set(OIDN_PATH ${CMAKE_SOURCE_DIR}/libs/oidn)
set(BC7ENC_PATH ${CMAKE_SOURCE_DIR}/libs/bc7enc_rdo)

set(ARCH_FOLDER "x64")

# ---- SOURCE FILES ----
file(GLOB_RECURSE COMMON_SRC "src/common/*.cpp")
file(GLOB_RECURSE COMMON_HDR "src/common/*.h" "src/common/*.hpp")

file(GLOB_RECURSE ENGINE_SRC "src/engine/*.cpp")
file(GLOB_RECURSE ENGINE_HDR "src/engine/*.h" "src/engine/*.hpp")
set(GLAD_SRC "${GLAD_PATH}/src/glad.c")
set(MINIZ_SRC "${MINIZ_PATH}/src/miniz.c")

file(GLOB_RECURSE GAME_SRC "src/game/*.cpp")
file(GLOB_RECURSE GAME_HDR "src/game/*.h")

# ---- GAME STATIC LIB ----
add_library(Game STATIC ${GAME_SRC} ${GAME_HDR})
set_target_properties(Game PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_compile_definitions(Game PRIVATE GLM_ENABLE_EXPERIMENTAL ENGINE_BUILD)
target_include_directories(Game PRIVATE
    ${SDL3_PATH}/include
    ${GLM_PATH}/include
    ${BOX3D_PATH}/include
    ${MINIAUDIO_PATH}/include
    ${CMAKE_SOURCE_DIR}/Game_Template/shaders
    src/common
    src/engine
    src/game
)

# ---- ENGINE DLL ----
add_library(Engine SHARED ${ENGINE_SRC} ${ENGINE_HDR} ${COMMON_HDR} ${GLAD_SRC} ${MINIZ_SRC})

if(UNIX)
    set_target_properties(Engine PROPERTIES INSTALL_RPATH "$ORIGIN")
    set_target_properties(Engine PROPERTIES BUILD_WITH_INSTALL_RPATH TRUE)
endif()

target_compile_definitions(Engine PRIVATE GLM_ENABLE_EXPERIMENTAL ENGINE_BUILD)

target_include_directories(Engine PRIVATE
    ${SDL3_PATH}/include
    ${SDL_TTF_PATH}/include
    ${GLM_PATH}/include
    ${GLAD_PATH}/include
    ${BOX3D_PATH}/include
    ${CGLTF_PATH}/include
    ${MINIAUDIO_PATH}/include
    ${DISCORDRPC_PATH}/include
    ${PLMPEG_PATH}/include
    ${MINISPEC_PATH}/include
    ${MINIZ_PATH}/include
    ${CMAKE_SOURCE_DIR}/Game_Template/shaders
    src/common
    src/engine
    src/game
)

# ---- LINKING ----
find_package(OpenGL REQUIRED)

if(WIN32)
    target_link_libraries(Engine PRIVATE Game)

    target_link_options(Engine PRIVATE "/WHOLEARCHIVE:Game")

    target_link_libraries(Engine PRIVATE
        ${SDL3_PATH}/lib/${ARCH_FOLDER}/SDL3.lib
        ${SDL_TTF_PATH}/lib/${ARCH_FOLDER}/SDL3_ttf.lib
        ${BOX3D_PATH}/lib/${ARCH_FOLDER}/box3d.lib
        ${DISCORDRPC_PATH}/lib/${ARCH_FOLDER}/discord-rpc.lib
        OpenGL::GL
        ws2_32
    )
elseif(UNIX)
    target_link_libraries(Engine PRIVATE -Wl,--whole-archive Game -Wl,--no-whole-archive)

    target_link_libraries(Engine PRIVATE
        "${SDL3_PATH}/lib/linux/libSDL3.so"
        "${SDL_TTF_PATH}/lib/linux/libSDL3_ttf.so"
        "${BOX3D_PATH}/lib/linux/libbox3d.a"
        "${DISCORDRPC_PATH}/lib/linux/libdiscord-rpc.a"
        OpenGL::GL
        ${CMAKE_DL_LIBS}
        pthread
    )
endif()

# ---- LAUNCHER ----
add_executable(Launcher ${CMAKE_SOURCE_DIR}/src/launcher/launcher.cpp)
target_include_directories(Launcher PRIVATE src/common src/engine src/game)

if(WIN32)
    set(LAUNCHER_ICON_RC "${CMAKE_CURRENT_SOURCE_DIR}/src/launcher/resources/launcher.rc")
    set(LAUNCHER_MANIFEST "${CMAKE_CURRENT_SOURCE_DIR}/src/launcher/resources/launcher.manifest")
    target_sources(Launcher PRIVATE ${LAUNCHER_ICON_RC} ${LAUNCHER_MANIFEST})
    target_link_options(Launcher PRIVATE "/MANIFEST:EMBED" "/MANIFESTINPUT:${LAUNCHER_MANIFEST}" /subsystem:windows)
endif()

# ---- MAP COMPILER ----
file(GLOB COMPILER_SRC "src/tools/compiler/*.cpp")
file(GLOB COMPILER_HDR "src/tools/compiler/*.h")

add_executable(TectonicBuild
    ${COMPILER_SRC}
    ${COMPILER_HDR}
    ${COMMON_SRC}
    ${COMMON_HDR}
    "${XATLAS_PATH}/src/xatlas.cpp"
    ${MINIZ_SRC}
)

target_compile_definitions(TectonicBuild PRIVATE GLM_ENABLE_EXPERIMENTAL)
target_include_directories(TectonicBuild PRIVATE
    src/common
    src/tools/compiler
    ${GLM_PATH}/include
    ${CGLTF_PATH}/include
    ${XATLAS_PATH}/include
    ${MINIZ_PATH}/include
    ${OIDN_PATH}/include
)

find_package(Threads REQUIRED)
target_link_libraries(TectonicBuild PRIVATE Threads::Threads)

find_package(Vulkan REQUIRED)
find_program(GLSLC_EXECUTABLE glslc HINTS "$ENV{VULKAN_SDK}/bin" REQUIRED)

target_link_libraries(TectonicBuild PRIVATE Vulkan::Vulkan)

if(WIN32)
    target_link_libraries(TectonicBuild PRIVATE "${OIDN_PATH}/lib/${ARCH_FOLDER}/OpenImageDenoise.lib")
    file(GLOB OIDN_WIN_DLLS "${OIDN_PATH}/lib/${ARCH_FOLDER}/*.dll")
    if(OIDN_WIN_DLLS)
        add_custom_command(TARGET TectonicBuild POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different ${OIDN_WIN_DLLS} $<TARGET_FILE_DIR:TectonicBuild>
        )
    endif()
elseif(UNIX)
    target_link_libraries(TectonicBuild PRIVATE "${OIDN_PATH}/lib/linux/libOpenImageDenoise.so")
    target_link_options(TectonicBuild PRIVATE "-Wl,--disable-new-dtags")
    set_target_properties(TectonicBuild PROPERTIES
        BUILD_WITH_INSTALL_RPATH TRUE
        BUILD_RPATH "$ORIGIN:${OIDN_PATH}/lib/linux"
        LINK_OPTIONS "-Wl,-rpath-link,${OIDN_PATH}/lib/linux"
        INSTALL_RPATH "$ORIGIN:${OIDN_PATH}/lib/linux"
    )
    add_custom_command(TARGET TectonicBuild POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory "${OIDN_PATH}/lib/linux" $<TARGET_FILE_DIR:TectonicBuild>
    )
endif()

set(BAKE_COMP_IN "${CMAKE_SOURCE_DIR}/src/tools/compiler/shaders/bake_lightmap.comp")
set(BAKE_COMP_OUT "${CMAKE_CURRENT_BINARY_DIR}/bake_lightmap.spv")
add_custom_command(
    OUTPUT ${BAKE_COMP_OUT}
    COMMAND ${GLSLC_EXECUTABLE} --target-env=vulkan1.2 -O ${BAKE_COMP_IN} -o ${BAKE_COMP_OUT}
    DEPENDS ${BAKE_COMP_IN}
    COMMENT "Compiling bake_lightmap.comp -> SPIR-V"
)
add_custom_target(CompilerShaders DEPENDS ${BAKE_COMP_OUT})
add_dependencies(TectonicBuild CompilerShaders)
target_compile_definitions(TectonicBuild PRIVATE TECTONIC_BAKE_SPV_PATH="${BAKE_COMP_OUT}")
add_custom_command(TARGET TectonicBuild POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different ${BAKE_COMP_OUT} $<TARGET_FILE_DIR:TectonicBuild>/bake_lightmap.spv
)


# ---- ASSET IMPORTER ----
file(GLOB IMPORTER_SRC "src/tools/importer/*.cpp")
file(GLOB IMPORTER_HDR "src/tools/importer/*.h")

add_executable(TectonicImport
    ${IMPORTER_SRC}
    ${IMPORTER_HDR}
    "${BC7ENC_PATH}/src/bc7enc.cpp"
)

target_include_directories(TectonicImport PRIVATE
    src/tools/importer
    ${CGLTF_PATH}/include
    ${STB_IMAGE_PATH}/include
    ${BC7ENC_PATH}/include
)


# ---- LEVEL EDITOR ----
find_package(Qt6 COMPONENTS Widgets OpenGLWidgets QUIET)
if(Qt6_FOUND)
    file(GLOB_RECURSE EDITOR_SRC "src/tools/editor/*.cpp")
    file(GLOB_RECURSE EDITOR_HDR "src/tools/editor/*.h")

    add_executable(TectonicEdit
        ${EDITOR_SRC}
        ${EDITOR_HDR}
        ${COMMON_SRC}
        ${COMMON_HDR}
    )

    set_target_properties(TectonicEdit PROPERTIES AUTOMOC ON)
    target_include_directories(TectonicEdit PRIVATE
        src/common
        src/tools/editor
        src/tools/editor/assets
        src/tools/editor/core
        src/tools/editor/math
        src/tools/editor/render
        src/tools/editor/ui
        ${GLM_PATH}/include
        ${CGLTF_PATH}/include
        ${MINIAUDIO_PATH}/include
        )

    target_link_libraries(TectonicEdit PRIVATE
        Qt6::Widgets
        Qt6::OpenGLWidgets
        OpenGL::GL
    )

    if(WIN32)
    elseif(UNIX)
        target_link_libraries(TectonicEdit PRIVATE ${CMAKE_DL_LIBS} pthread)
    endif()

    if(UNIX)
        get_target_property(QT6_CORE_LOC Qt6::Core LOCATION)
        get_filename_component(QT6_LIB_DIR "${QT6_CORE_LOC}" DIRECTORY)
        set_target_properties(TectonicEdit PROPERTIES
            BUILD_RPATH "${QT6_LIB_DIR}"
            LINK_OPTIONS "-Wl,-rpath-link,${QT6_LIB_DIR}"
            INSTALL_RPATH "$ORIGIN:${QT6_LIB_DIR}"
        )
    endif()
else()
    message(STATUS "Qt6 not found. Set CMAKE_PREFIX_PATH to your Qt6 gcc_64 folder to build TectonicEdit.")
endif()

# ---- DLL COPY ----
if (WIN32)
    add_custom_command(TARGET Engine POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${SDL3_PATH}/lib/${ARCH_FOLDER}/SDL3.dll"
        "${SDL_TTF_PATH}/lib/${ARCH_FOLDER}/SDL3_ttf.dll"
        $<TARGET_FILE_DIR:Engine>
    )
elseif(UNIX)
    add_custom_command(TARGET Engine POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different "${SDL3_PATH}/lib/linux/libSDL3.so" $<TARGET_FILE_DIR:Engine>/libSDL3.so.0
        COMMAND ${CMAKE_COMMAND} -E copy_if_different "${SDL3_PATH}/lib/linux/libSDL3.so" $<TARGET_FILE_DIR:Engine>/libSDL3.so
        COMMAND ${CMAKE_COMMAND} -E copy_if_different "${SDL_TTF_PATH}/lib/linux/libSDL3_ttf.so" $<TARGET_FILE_DIR:Engine>/libSDL3_ttf.so.0
        COMMAND ${CMAKE_COMMAND} -E copy_if_different "${SDL_TTF_PATH}/lib/linux/libSDL3_ttf.so" $<TARGET_FILE_DIR:Engine>/libSDL3_ttf.so
    )
endif()
