file(GLOB figure_audio_sources
        CONFIGURE_DEPENDS
        ${CMAKE_CURRENT_LIST_DIR}/*.h
        ${CMAKE_CURRENT_LIST_DIR}/*.cpp)

add_library(figure-audio STATIC ${figure_audio_sources})
target_include_directories(figure-audio PUBLIC ${CMAKE_CURRENT_LIST_DIR})
target_compile_features(figure-audio PUBLIC cxx_std_20)
