add_library(CalculatorCore SHARED
    src/CalculatorCore.cpp
    src/ExpressionParser.cpp
    src/CalcSession.cpp
)

target_include_directories(CalculatorCore
    PUBLIC  ${CMAKE_CURRENT_SOURCE_DIR}/include
    PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_compile_definitions(CalculatorCore PRIVATE CALCULATOR_CORE_EXPORTS)
set_target_properties(CalculatorCore PROPERTIES
    OUTPUT_NAME "CalculatorCore"
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
)

if (MSVC)
    target_compile_options(CalculatorCore PRIVATE /W4 /EHsc)
else()
    target_compile_options(CalculatorCore PRIVATE -Wall -Wextra)
endif()
