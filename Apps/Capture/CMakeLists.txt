file(GLOB sources CONFIGURE_DEPENDS "*.cpp" "*.h")

eacp_add_app(Capture CONSOLE
        ${sources}
        ../MissingFigure/GamePicture.cpp)
target_link_libraries(Capture PRIVATE
        figure-canal
        figure-deskplace
        figure-fields
        figure-game
        figure-places
        figure-render)
set_default_target_setting(Capture)

if (MISSING_FIGURE_BUILD_TESTS)
    add_test(NAME Capture/writesTheStair
            COMMAND Capture --view stair --size 320x180
                    --out "${CMAKE_BINARY_DIR}/captures/stair-smoke.png")
endif ()
