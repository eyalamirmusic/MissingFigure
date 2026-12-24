file(GLOB_RECURSE sources CONFIGURE_DEPENDS "*.cpp" "*.h")

add_library(figure-world STATIC ${sources})
target_link_libraries(figure-world PUBLIC figure-core figure-audio)
set_default_target_setting(figure-world)
