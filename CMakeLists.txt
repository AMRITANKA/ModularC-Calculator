cmake_minimum_required(VERSION 3.16)
project(ModularCalculator LANGUAGES CXX)

if (NOT WIN32)
    message(FATAL_ERROR
        "This project targets Windows (Win32 API + GDI+) and produces "
        "CalculatorCore.dll + CalculatorApp.exe. Configure it on Windows "
        "with MSVC (Visual Studio) or MinGW-w64. See README.md.")
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Single output directory so CalculatorApp.exe and CalculatorCore.dll
# always land side by side, ready to run/copy/zip.
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
foreach(OUTPUTCONFIG ${CMAKE_CONFIGURATION_TYPES})
    string(TOUPPER ${OUTPUTCONFIG} OUTPUTCONFIG)
    set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_${OUTPUTCONFIG} ${CMAKE_BINARY_DIR}/bin)
endforeach()

add_subdirectory(core)
add_subdirectory(ui)
