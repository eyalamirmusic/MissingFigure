file(GLOB sources CONFIGURE_DEPENDS "*.cpp" "*.h")

add_library(figure-canal STATIC ${sources})
target_link_libraries(figure-canal PUBLIC
        figure-world
        figure-bridge-puzzle
        figure-span
        figure-traversal
        figure-play)
set_default_target_setting(figure-canal)
