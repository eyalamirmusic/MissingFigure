file(GLOB sources CONFIGURE_DEPENDS "*.cpp" "*.h")

add_library(figure-bookpassage STATIC ${sources})
target_link_libraries(figure-bookpassage PUBLIC
        figure-core
        figure-court
        figure-desk
        figure-forms
        figure-play
        figure-traversal
        figure-world)
set_default_target_setting(figure-bookpassage)
