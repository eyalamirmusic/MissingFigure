# The bird itself, on figure-core alone.
file(GLOB sources CONFIGURE_DEPENDS "*.cpp" "*.h")
list(FILTER sources EXCLUDE REGEX "BirdFormPlace")

add_library(figure-bird-form STATIC ${sources})
target_link_libraries(figure-bird-form PUBLIC figure-core)
set_default_target_setting(figure-bird-form)

# The place it is studied in, under the name Lib/Places expects.
add_library(figure-birdform STATIC BirdFormPlace.cpp BirdFormPlace.h)
target_link_libraries(figure-birdform PUBLIC figure-bird-form figure-world)
set_default_target_setting(figure-birdform)
