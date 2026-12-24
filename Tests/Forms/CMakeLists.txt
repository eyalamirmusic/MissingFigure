file(GLOB sources CONFIGURE_DEPENDS "*.cpp")

nano_add_executable(FigureFormsTests
        SOURCES ${sources}
        TARGETS figure-forms)
