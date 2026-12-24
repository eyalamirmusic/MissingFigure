file(GLOB sources CONFIGURE_DEPENDS "*.cpp")

nano_add_executable(FigureReptilesTests
        SOURCES ${sources}
        TARGETS figure-reptiles)
