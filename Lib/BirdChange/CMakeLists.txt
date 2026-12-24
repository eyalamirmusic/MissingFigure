# The body between person and bird. Apart from figure-bird-form, which the flocks use on
# figure-core alone.
file(GLOB sources CONFIGURE_DEPENDS "*.cpp" "*.h")
list(FILTER sources EXCLUDE REGEX "BirdChangePlace")

add_library(figure-bird-change STATIC ${sources})
target_link_libraries(figure-bird-change PUBLIC
        figure-bird-form
        figure-figures
        figure-forms)
set_default_target_setting(figure-bird-change)

# The place it is studied in, under the name Lib/Places expects.
add_library(figure-birdchange STATIC BirdChangePlace.cpp BirdChangePlace.h)
target_link_libraries(figure-birdchange PUBLIC figure-bird-change figure-world)
set_default_target_setting(figure-birdchange)
