file(GLOB sources CONFIGURE_DEPENDS "*.cpp" "*.h")

add_library(figure-core STATIC ${sources})
target_include_directories(figure-core PUBLIC "${FIGURE_LIB_ROOT}")
target_link_libraries(figure-core PUBLIC eacp-core)
set_default_target_setting(figure-core)
