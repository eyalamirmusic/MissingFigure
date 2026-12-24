file(GLOB sources CONFIGURE_DEPENDS "*.cpp" "*.h")

add_library(figure-render STATIC ${sources})
target_link_libraries(figure-render PUBLIC figure-core eacp-gpu
        PRIVATE eacp-models-blocks)
set_default_target_setting(figure-render)
