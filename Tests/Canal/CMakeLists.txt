file(GLOB sources CONFIGURE_DEPENDS "*.cpp")

nano_add_executable(FigureCanalTests
        SOURCES ${sources}
        TARGETS figure-canal figure-game)
