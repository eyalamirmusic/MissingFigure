file(GLOB sources CONFIGURE_DEPENDS "*.cpp")

nano_add_executable(FigureGameTests
        SOURCES ${sources}
        TARGETS figure-game figure-canal figure-deskplace figure-fields)
