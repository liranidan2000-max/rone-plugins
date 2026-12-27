# licence_file - offline checks of Source/BundleLicenseFile.h and LicenseHandler (see licence_file.cpp).
# Works on a file in the temp folder: it never opens the real licence, the registry or a server.
#   cmake -S RonePluginsCenter/tests/licence_file -B <build> -DJUCE_DIR=<JUCE source>
#   cmake --build <build> --config Release      then run licence_file (exit code 0 = all pass)
cmake_minimum_required(VERSION 3.22)
project(LicenceFile VERSION 0.1.0 LANGUAGES C CXX)
if(APPLE)
    enable_language(OBJC)
    enable_language(OBJCXX)
endif()
set(CMAKE_CXX_STANDARD 17)
set(JUCE_DIR "" CACHE PATH "JUCE source")
set(CENTER_SOURCE "${CMAKE_CURRENT_SOURCE_DIR}/../../Source" CACHE PATH "The Center sources under test")
option(OLD_CODE "The sources from before 27.12.2026 (no flushPending)" OFF)
add_subdirectory("${JUCE_DIR}" juce)
juce_add_console_app(licence_file PRODUCT_NAME "licence_file")
juce_generate_juce_header(licence_file)

# The real LicenseHandler, talking to a small server inside the test.
file(READ "${CENTER_SOURCE}/LicenseHandler.cpp" handler)
string(REPLACE "https://api.lemonsqueezy.com" "http://127.0.0.1:18427" handler "${handler}")
string(REPLACE "startTimer (15000)" "startTimer (300)" handler "${handler}")
if(handler MATCHES "lemonsqueezy.com")
    message(FATAL_ERROR "the test would reach the real licence server")
endif()
file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/LicenseHandlerUnderTest.cpp" "${handler}")

target_sources(licence_file PRIVATE licence_file.cpp "${CMAKE_CURRENT_BINARY_DIR}/LicenseHandlerUnderTest.cpp")
target_include_directories(licence_file PRIVATE "${CENTER_SOURCE}")
target_compile_definitions(licence_file PRIVATE JUCE_USE_CURL=0 JUCE_WEB_BROWSER=0 JUCE_MODAL_LOOPS_PERMITTED=1
    "RONE_LICENCE_FILE_FOR_TESTS=juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile(\"rone-licence-file-test\").getChildFile(\"BundleLicense.xml\")")
if(OLD_CODE)
    target_compile_definitions(licence_file PRIVATE OLD_CODE=1)
endif()
target_link_libraries(licence_file PRIVATE juce::juce_core juce::juce_events
    juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
if(MSVC)
    target_compile_options(licence_file PRIVATE /utf-8)
    target_link_libraries(licence_file PRIVATE advapi32)
endif()
