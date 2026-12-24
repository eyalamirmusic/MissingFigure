file(GLOB sources CONFIGURE_DEPENDS "*.cpp")

nano_add_executable(FigureTraversalTests
        SOURCES ${sources}
        TARGETS figure-traversal)
