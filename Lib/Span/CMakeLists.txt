file(GLOB sources CONFIGURE_DEPENDS "*.cpp" "*.h")

add_library(figure-span STATIC ${sources})
target_link_libraries(figure-span PUBLIC figure-core)
set_default_target_setting(figure-span)
