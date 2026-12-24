file(GLOB sources CONFIGURE_DEPENDS "*.cpp")

nano_add_executable(FigureLizardTests
        SOURCES ${sources}
        TARGETS figure-lizard)
