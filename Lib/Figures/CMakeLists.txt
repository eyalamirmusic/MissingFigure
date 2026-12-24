file(GLOB_RECURSE sources CONFIGURE_DEPENDS "*.cpp" "*.h")

add_library(figure-figures STATIC ${sources})
target_link_libraries(figure-figures PUBLIC figure-core)
set_default_target_setting(figure-figures)
