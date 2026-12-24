file(GLOB sources CONFIGURE_DEPENDS "*.cpp")

nano_add_executable(FigureWorldTests
        SOURCES ${sources}
        TARGETS figure-world)
