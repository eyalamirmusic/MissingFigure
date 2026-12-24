file(GLOB sources CONFIGURE_DEPENDS "*.cpp")

nano_add_executable(FigurePlayFormsTests
        SOURCES ${sources}
        TARGETS figure-play)
