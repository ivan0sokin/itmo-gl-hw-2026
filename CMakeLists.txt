cmake_minimum_required(VERSION 3.24)
project(itmo-gl-hw-2026 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

include(FetchContent)
add_subdirectory(third_party)
add_subdirectory(gltfloader)

function(declare_model name sha256)
    FetchContent_Declare(${name}
        URL https://raw.githubusercontent.com/EkatherinaS/itmo-gl-hw-2026/9ac20ba06dc7bf1b5d392be6d905da501dda7210/models/${name}.glb
        URL_HASH SHA256=${sha256}
        DOWNLOAD_NO_EXTRACT TRUE
    )
endfunction()

declare_model(portal_gun 5077917f9385e910115988a3619e7153d93e32636f3fbb7c630c306dd7f0a9f7)
declare_model(coliseum a2f84bf42d51fc381cf744b2c835519c96d378e49ef7f90b1474e65b7914b3c9)
declare_model(christmas_village f7a31fbd7a92982ed1a597fa0996ef815851981ad7cc393d85ad4344918bea98)
FetchContent_Declare(sponza
    URL https://raw.githubusercontent.com/Breush/lava-assets/89865b641629f1e9951c18e0463870c477d882a6/models/sponza.glb
    URL_HASH SHA256=8eade0d66be99f2925558845680c01abfca8035fac14cc4ead03919309b3bd9f
    DOWNLOAD_NO_EXTRACT TRUE
)
FetchContent_MakeAvailable(portal_gun coliseum christmas_village sponza)

add_executable(itmo-gl-hw-2026
    main.cpp
    camera.cpp
    camera.h
    ssao.cpp
    ssao.h
    window.cpp
    window.h
    openglwidget.cpp
    openglwidget.h
    shaders/template.fs
    shaders/template.vs
    shaders/ssao.fs
    shaders/ssao.vs
)

target_link_libraries(itmo-gl-hw-2026 PRIVATE
    imgui
    glfw
    gltfloader
    glm::glm
    glad
)

add_custom_target(copy_assets ALL
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/shaders"
        "$<TARGET_FILE_DIR:itmo-gl-hw-2026>/shaders"
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/models"
        "${portal_gun_SOURCE_DIR}"
        "${coliseum_SOURCE_DIR}"
        "${christmas_village_SOURCE_DIR}"
        "${sponza_SOURCE_DIR}"
        "$<TARGET_FILE_DIR:itmo-gl-hw-2026>/models"
    VERBATIM
)
add_dependencies(itmo-gl-hw-2026 copy_assets)
