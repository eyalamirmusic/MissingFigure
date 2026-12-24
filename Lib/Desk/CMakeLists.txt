file(GLOB sources CONFIGURE_DEPENDS "*.cpp" "*.h")

add_library(figure-desk STATIC ${sources})
target_link_libraries(figure-desk PUBLIC figure-world)
set_default_target_setting(figure-desk)
