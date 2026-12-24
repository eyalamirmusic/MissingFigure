file(GLOB sources CONFIGURE_DEPENDS "*.cpp")

nano_add_executable(FigureFlightTests
        SOURCES ${sources}
        TARGETS figure-flight)
