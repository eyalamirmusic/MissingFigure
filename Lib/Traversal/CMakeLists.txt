file(GLOB sources CONFIGURE_DEPENDS "*.cpp" "*.h")

add_library(figure-traversal STATIC ${sources})
target_link_libraries(figure-traversal PUBLIC figure-core)
set_default_target_setting(figure-traversal)
