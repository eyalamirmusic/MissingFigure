if (NOT TARGET figure-render)
    return()
endif ()

file(GLOB sources CONFIGURE_DEPENDS "*.cpp")

nano_add_executable(FigureRenderTests
        SOURCES ${sources}
        TARGETS figure-render)
