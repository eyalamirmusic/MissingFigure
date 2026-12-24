file(GLOB sources CONFIGURE_DEPENDS "*.cpp")

nano_add_executable(FigureBirdChangeTests
        SOURCES ${sources}
        TARGETS figure-bird-change)
