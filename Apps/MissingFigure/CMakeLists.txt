file(GLOB sources CONFIGURE_DEPENDS "*.cpp" "*.h")

eacp_add_app(MissingFigure ${sources}
        BUNDLE_ID com.eyalamir.missingfigure
        DISPLAY_NAME "The Missing Figure"
        DESCRIPTION "A walk through a book of prints.")

target_link_libraries(MissingFigure PRIVATE
        figure-game
        figure-places
        figure-render
        figure-audio
        MakeASound)
set_target_properties(MissingFigure PROPERTIES MACOSX_BUNDLE TRUE)

eacp_set_gui_subsystem(MissingFigure)
set_default_target_setting(MissingFigure)
