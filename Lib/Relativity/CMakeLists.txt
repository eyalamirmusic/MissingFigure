file(GLOB sources CONFIGURE_DEPENDS "*.cpp" "*.h")

add_library(figure-relativity STATIC ${sources})
target_link_libraries(figure-relativity
        PUBLIC figure-court figure-figures figure-play
        PRIVATE figure-court-gardens)
set_default_target_setting(figure-relativity)
