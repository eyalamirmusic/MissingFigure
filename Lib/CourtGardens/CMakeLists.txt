file(GLOB_RECURSE sources CONFIGURE_DEPENDS "*.cpp" "*.h")

add_library(figure-court-gardens STATIC ${sources})
target_link_libraries(figure-court-gardens PUBLIC figure-court)
set_default_target_setting(figure-court-gardens)
