file(GLOB sources CONFIGURE_DEPENDS "*.cpp")

nano_add_executable(FigureSpanTests
        SOURCES ${sources}
        TARGETS figure-span)
