# The places the app and Capture can open, in the order they are listed. Adding one
# is one line here: <Name> means the library figure-<name>, whose <Name/NamePlace.h>
# declares `const Vector<NamedView>& <name>NamedViews()`.
set(places
        Relativity
        Reptiles
        Canal
        BookPassage
        DeskPlace
        Fields
        BirdForm
        BirdChange
        Play)

set(place_includes "")
set(place_views "")
set(place_libraries "")

foreach (place IN LISTS places)
    string(TOLOWER "${place}" place_lower)
    string(APPEND place_includes "#include <${place}/${place}Place.h>\n")
    string(APPEND place_views "    addAll(views, ${place_lower}NamedViews());\n")
    list(APPEND place_libraries "figure-${place_lower}")
endforeach ()

configure_file(RegisteredViews.cpp.in RegisteredViews.cpp @ONLY)

file(GLOB sources CONFIGURE_DEPENDS "*.cpp" "*.h")

add_library(figure-places STATIC
        ${sources}
        "${CMAKE_CURRENT_BINARY_DIR}/RegisteredViews.cpp")
target_link_libraries(figure-places PUBLIC figure-world PRIVATE ${place_libraries})
set_default_target_setting(figure-places)
