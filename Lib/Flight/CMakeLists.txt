file(GLOB sources CONFIGURE_DEPENDS "*.cpp" "*.h")

add_library(figure-flight STATIC ${sources})
target_link_libraries(figure-flight PUBLIC figure-traversal)
set_default_target_setting(figure-flight)
