set(NANO_TEST_GROUP_BY PREFIX)

# One suite per library: Tests/<Library>/ holds its sources and its CMakeLists.
file(GLOB suite_lists
        CONFIGURE_DEPENDS
        RELATIVE "${CMAKE_CURRENT_SOURCE_DIR}"
        "*/CMakeLists.txt")

foreach (suite_list IN LISTS suite_lists)
    get_filename_component(suite "${suite_list}" DIRECTORY)
    add_subdirectory("${suite}")
endforeach ()
