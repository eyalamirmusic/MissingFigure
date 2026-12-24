file(GLOB sources CONFIGURE_DEPENDS "*.cpp" "*.h")

add_library(figure-play STATIC ${sources})
target_link_libraries(figure-play PUBLIC
        figure-world
        figure-traversal
        figure-figures
        figure-lizard
        figure-forms
        figure-flight
        figure-bird-change)
set_default_target_setting(figure-play)
