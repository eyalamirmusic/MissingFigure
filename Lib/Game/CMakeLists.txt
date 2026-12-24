file(GLOB sources CONFIGURE_DEPENDS "*.cpp" "*.h")

add_library(figure-game STATIC ${sources})
target_link_libraries(figure-game
        PUBLIC figure-world figure-play figure-journey figure-relativity
        PRIVATE figure-canal figure-deskplace figure-fields)
set_default_target_setting(figure-game)
