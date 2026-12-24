file(GLOB sources CONFIGURE_DEPENDS "*.cpp")

nano_add_executable(FigureCoreTests
        SOURCES ${sources}
        TARGETS figure-core)
