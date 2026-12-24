file(GLOB sources CONFIGURE_DEPENDS "*.cpp" "*.h")

add_library(figure-journey STATIC ${sources})
target_link_libraries(figure-journey
        PUBLIC figure-core figure-traversal figure-span
        PRIVATE figure-lizard)
set_default_target_setting(figure-journey)
