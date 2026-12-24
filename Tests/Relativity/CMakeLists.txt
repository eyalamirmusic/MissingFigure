file(GLOB sources CONFIGURE_DEPENDS "*.cpp")

nano_add_executable(FigureRelativityTests
        SOURCES ${sources}
        TARGETS figure-relativity)
