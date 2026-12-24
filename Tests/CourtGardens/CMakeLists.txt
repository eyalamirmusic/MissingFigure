file(GLOB sources CONFIGURE_DEPENDS "*.cpp")

nano_add_executable(FigureCourtGardensTests
        SOURCES ${sources}
        TARGETS figure-court-gardens)
