file(GLOB sources CONFIGURE_DEPENDS "*.cpp" "*.h")

add_library(figure-forms STATIC ${sources})
target_link_libraries(figure-forms PUBLIC
        figure-world
        figure-traversal
        figure-figures
        figure-lizard)
set_default_target_setting(figure-forms)
