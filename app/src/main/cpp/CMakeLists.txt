cmake_minimum_required(VERSION 3.22.1)
project(mygame LANGUAGES C CXX)

find_package(game-activity REQUIRED CONFIG)

add_library(mygame SHARED
    main.cpp
    renderer.cpp
)

target_link_options(mygame PRIVATE
    "-Wl,-u,Java_com_google_androidgamesdk_GameActivity_initializeNativeCode"
    "-Wl,-z,max-page-size=16384"
)

target_link_libraries(mygame
    game-activity::game-activity_static
    EGL
    GLESv3
    android
    log
)
