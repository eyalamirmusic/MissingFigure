file(GLOB sources CONFIGURE_DEPENDS "*.cpp")

nano_add_executable(FigureDeskTests
        SOURCES ${sources}
        TARGETS figure-desk)
