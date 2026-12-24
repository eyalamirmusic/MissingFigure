file(GLOB sources CONFIGURE_DEPENDS "*.cpp")

nano_add_executable(FigureFiguresTests
        SOURCES ${sources}
        TARGETS figure-figures)
