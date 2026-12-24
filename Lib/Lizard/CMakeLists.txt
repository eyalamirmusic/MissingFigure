file(GLOB sources CONFIGURE_DEPENDS "*.cpp" "*.h")

add_library(figure-lizard STATIC ${sources})
target_link_libraries(figure-lizard PUBLIC figure-core)
set_default_target_setting(figure-lizard)
