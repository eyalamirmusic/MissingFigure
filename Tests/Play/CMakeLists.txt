file(GLOB sources CONFIGURE_DEPENDS "*.cpp")

nano_add_executable(FigurePlayTests
        SOURCES ${sources}
        TARGETS figure-play figure-relativity figure-canal figure-bookpassage
                figure-game)
