file(GLOB sources CONFIGURE_DEPENDS "*.cpp")

nano_add_executable(FigureBookPassageTests
        SOURCES ${sources}
        TARGETS figure-bookpassage)
