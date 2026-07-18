add_executable(CalculatorApp WIN32
    src/main.cpp
    src/MainWindow.cpp
    src/GdiPlusRenderer.cpp
    src/CoreLoader.cpp
    resources/resource.rc
)

target_include_directories(CalculatorApp
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
        ${CMAKE_CURRENT_SOURCE_DIR}/resources
        ${CMAKE_SOURCE_DIR}/core/include   # for CalculatorCore.h (shared ABI header only)
)

set_target_properties(CalculatorApp PROPERTIES
    OUTPUT_NAME "CalculatorApp"
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
)

# NOTE: CalculatorApp does NOT link against CalculatorCore.lib.
# It loads CalculatorCore.dll dynamically at runtime (see CoreLoader.cpp),
# which is why gdiplus/gdi32/user32 are linked here but CalculatorCore is not.
target_link_libraries(CalculatorApp PRIVATE gdiplus gdi32 user32 comctl32 msimg32)

if (MSVC)
    target_compile_options(CalculatorApp PRIVATE /W4 /EHsc)
else()
    target_compile_options(CalculatorApp PRIVATE -Wall -Wextra -municode)
endif()

# Make sure CalculatorCore.dll ends up next to CalculatorApp.exe after every build.
add_custom_command(TARGET CalculatorApp POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        $<TARGET_FILE:CalculatorCore>
        $<TARGET_FILE_DIR:CalculatorApp>
    COMMENT "Copying CalculatorCore.dll next to CalculatorApp.exe"
)
add_dependencies(CalculatorApp CalculatorCore)
