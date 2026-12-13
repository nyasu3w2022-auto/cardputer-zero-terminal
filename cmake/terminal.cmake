# libvterm is vendored at v0.3.3 (see third_party/README.md).
if(NOT CMAKE_SYSTEM_NAME STREQUAL "Linux")
    message(FATAL_ERROR "The terminal PTY/evdev backend currently supports Linux only. Use Linux or WSL with a Linux preset.")
endif()
file(GLOB VTERM_SOURCES CONFIGURE_DEPENDS "${PROJECT_SOURCE_DIR}/third_party/libvterm/src/*.c")
add_library(vterm_vendor STATIC ${VTERM_SOURCES})
target_include_directories(vterm_vendor PUBLIC "${PROJECT_SOURCE_DIR}/third_party/libvterm/include")
target_include_directories(vterm_vendor PRIVATE "${PROJECT_SOURCE_DIR}/third_party/libvterm/src")
set_target_properties(vterm_vendor PROPERTIES C_STANDARD 99 C_STANDARD_REQUIRED YES)

include(CTest)
# Runtime tests execute on the host, not while cross compiling.
if(BUILD_TESTING AND NOT CMAKE_CROSSCOMPILING)
    add_executable(test_terminal_core tests/test_terminal_core.cpp
        src/model/terminal_model.cpp src/model/terminal_viewport.cpp)
    target_include_directories(test_terminal_core PRIVATE src/model src)
    target_link_libraries(test_terminal_core PRIVATE vterm_vendor)
    add_test(NAME terminal_core COMMAND test_terminal_core)

    add_executable(test_terminal_vt100 tests/test_terminal_vt100.cpp
        src/model/terminal_model.cpp)
    target_include_directories(test_terminal_vt100 PRIVATE src src/model)
    target_link_libraries(test_terminal_vt100 PRIVATE vterm_vendor)
    add_test(NAME terminal_vt100 COMMAND test_terminal_vt100)

    add_executable(test_terminal_bell tests/test_terminal_bell.cpp
        src/model/terminal_model.cpp)
    target_include_directories(test_terminal_bell PRIVATE src src/model)
    target_link_libraries(test_terminal_bell PRIVATE vterm_vendor)
    add_test(NAME terminal_bell COMMAND test_terminal_bell)

    add_executable(test_terminal_protocol tests/test_terminal_protocol.cpp
        src/model/terminal_model.cpp src/platform/pty_session.cpp)
    target_include_directories(test_terminal_protocol PRIVATE src src/model src/platform)
    target_link_libraries(test_terminal_protocol PRIVATE vterm_vendor util)
    add_test(NAME terminal_protocol COMMAND test_terminal_protocol)
    set_tests_properties(terminal_protocol PROPERTIES TIMEOUT 20)

    add_executable(test_terminal_viewmodel tests/test_terminal_viewmodel.cpp
        src/viewmodel/terminal_viewmodel.cpp src/model/terminal_model.cpp src/model/terminal_viewport.cpp
        src/platform/pty_session.cpp)
    target_include_directories(test_terminal_viewmodel PRIVATE src src/platform src/model src/viewmodel)
    target_link_libraries(test_terminal_viewmodel PRIVATE vterm_vendor util)
    add_test(NAME terminal_viewmodel COMMAND test_terminal_viewmodel)

    add_executable(test_terminal_keyboard tests/test_terminal_keyboard.cpp
        src/model/terminal_model.cpp src/model/terminal_viewport.cpp
        src/viewmodel/terminal_viewmodel.cpp src/platform/terminal_keymap.cpp
        src/platform/pty_session.cpp)
    target_include_directories(test_terminal_keyboard PRIVATE src src/model src/platform)
    target_link_libraries(test_terminal_keyboard PRIVATE vterm_vendor util)
    add_test(NAME terminal_keyboard COMMAND test_terminal_keyboard)
    set_tests_properties(terminal_keyboard PROPERTIES TIMEOUT 15)

    add_executable(test_pty tests/test_pty.cpp src/platform/pty_session.cpp
        src/platform/terminal_keymap.cpp)
    target_include_directories(test_pty PRIVATE src/platform src third_party/libvterm/include)
    target_link_libraries(test_pty PRIVATE vterm_vendor util)
    add_test(NAME pty_session COMMAND test_pty)
    set_tests_properties(pty_session PROPERTIES TIMEOUT 30)

    add_executable(test_terminal_input tests/test_terminal_input.cpp
        src/platform/terminal_input.cpp src/platform/terminal_keymap.cpp)
    target_include_directories(test_terminal_input PRIVATE src/platform src)
    target_link_libraries(test_terminal_input PRIVATE vterm_vendor)
    add_test(NAME terminal_input COMMAND test_terminal_input)

    add_executable(test_bitmap_font tests/test_bitmap_font.cpp src/view/widgets/bitmap_font.cpp)
    target_include_directories(test_bitmap_font PRIVATE src/view/widgets)
    target_compile_definitions(test_bitmap_font PRIVATE FONT_ROOT="${PROJECT_SOURCE_DIR}/assets/fonts")
    add_test(NAME bitmap_font COMMAND test_bitmap_font)
endif()
