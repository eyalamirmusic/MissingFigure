file(GLOB sources CONFIGURE_DEPENDS "*.cpp")

nano_add_executable(FigureDeskPlaceTests
        SOURCES ${sources}
        TARGETS figure-deskplace figure-game)
