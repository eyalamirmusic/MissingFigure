file(GLOB sources CONFIGURE_DEPENDS "*.cpp" "*.h")

add_library(figure-fields STATIC ${sources})
target_link_libraries(figure-fields PUBLIC figure-world figure-play figure-bird-form)
set_default_target_setting(figure-fields)
