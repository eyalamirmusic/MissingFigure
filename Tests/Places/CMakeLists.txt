file(GLOB sources CONFIGURE_DEPENDS "*.cpp")

nano_add_executable(FigurePlacesTests
        SOURCES ${sources}
        TARGETS figure-places)
