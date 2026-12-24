file(GLOB sources CONFIGURE_DEPENDS "*.cpp" "*.h")

add_library(figure-deskplace STATIC ${sources})
target_link_libraries(figure-deskplace PUBLIC
        figure-reptiles
        figure-bookpassage
        figure-play)
set_default_target_setting(figure-deskplace)
