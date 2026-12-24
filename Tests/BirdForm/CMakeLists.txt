file(GLOB sources CONFIGURE_DEPENDS "*.cpp")

nano_add_executable(FigureBirdFormTests
        SOURCES ${sources}
        TARGETS figure-bird-form)
