file(GLOB sources CONFIGURE_DEPENDS "*.cpp" "*.h")

add_library(figure-reptiles STATIC ${sources})
target_link_libraries(figure-reptiles PUBLIC
        figure-world
        figure-desk
        figure-lizard
        figure-traversal
        figure-play)
set_default_target_setting(figure-reptiles)
