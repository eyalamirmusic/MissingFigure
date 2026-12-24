# Every library is included as <Folder/Header.h>, relative to this directory.
set(FIGURE_LIB_ROOT "${CMAKE_CURRENT_SOURCE_DIR}")

file(GLOB library_lists
        CONFIGURE_DEPENDS
        RELATIVE "${CMAKE_CURRENT_SOURCE_DIR}"
        "*/CMakeLists.txt")

foreach (library_list IN LISTS library_lists)
    get_filename_component(library "${library_list}" DIRECTORY)

    if (library STREQUAL "Render" AND NOT EACP_HAS_GPU)
        continue()
    endif ()

    add_subdirectory("${library}")
endforeach ()
