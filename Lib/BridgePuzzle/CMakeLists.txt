file(GLOB sources CONFIGURE_DEPENDS "*.cpp" "*.h")

add_library(figure-bridge-puzzle STATIC ${sources})
target_link_libraries(figure-bridge-puzzle PUBLIC
        figure-core
        figure-span
        figure-traversal)
set_default_target_setting(figure-bridge-puzzle)
