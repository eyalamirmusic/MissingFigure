file(GLOB sources CONFIGURE_DEPENDS "*.cpp")

nano_add_executable(FigureCourtTests
        SOURCES ${sources}
        TARGETS figure-court)
