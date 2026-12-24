file(GLOB sources CONFIGURE_DEPENDS "*.cpp")

nano_add_executable(FigureAudioTests
        SOURCES ${sources}
        TARGETS figure-audio)
