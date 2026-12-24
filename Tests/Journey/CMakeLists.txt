file(GLOB sources CONFIGURE_DEPENDS "*.cpp")

nano_add_executable(FigureJourneyTests
        SOURCES ${sources}
        TARGETS figure-journey figure-court figure-canal)
