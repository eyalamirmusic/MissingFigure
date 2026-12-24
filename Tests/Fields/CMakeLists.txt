file(GLOB sources CONFIGURE_DEPENDS "*.cpp")

nano_add_executable(FigureFieldsTests
        SOURCES ${sources}
        TARGETS figure-fields figure-flight)
