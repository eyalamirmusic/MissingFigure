file(GLOB sources CONFIGURE_DEPENDS "*.cpp" "*.h")

add_library(figure-court STATIC ${sources})
target_link_libraries(figure-court PUBLIC figure-world)
set_default_target_setting(figure-court)
