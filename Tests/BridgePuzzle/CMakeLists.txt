file(GLOB sources CONFIGURE_DEPENDS "*.cpp")

nano_add_executable(FigureBridgePuzzleTests
        SOURCES ${sources}
        TARGETS figure-bridge-puzzle figure-canal)
