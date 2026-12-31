# The Center's crash details: what is read out of a macOS report, the steps before a crash, and real crashes of a child
# process. Its reports go to a folder of its own under TEMP, never to the real queue. Sends nothing.
cmake_minimum_required(VERSION 3.22)
project(CenterCrashProof VERSION 1.0.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded")
add_subdirectory("${JUCE_SRC}" juce)
juce_add_console_app(CenterCrashProof PRODUCT_NAME "CenterCrashProof")
juce_generate_juce_header(CenterCrashProof)
target_sources(CenterCrashProof PRIVATE main.cpp)
if(APPLE)
    enable_language(OBJCXX)
    set_source_files_properties(main.cpp PROPERTIES LANGUAGE OBJCXX)     # one of its crashes is an exception of the system's own kind
endif()
target_compile_definitions(CenterCrashProof PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 NOMINMAX=1
    JUCE_APPLICATION_VERSION_STRING="1.0.0")
target_link_libraries(CenterCrashProof PRIVATE juce::juce_core juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
