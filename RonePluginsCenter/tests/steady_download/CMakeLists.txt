# Not part of the Center's build. JUCE_DIR_SRC = a JUCE 8 checkout. Run: python run.py <the built program>
cmake_minimum_required(VERSION 3.22)
project(SteadyDownloadTest VERSION 1.0.0 LANGUAGES C CXX)
add_subdirectory("${JUCE_DIR_SRC}" juce EXCLUDE_FROM_ALL)
juce_add_console_app(steady_download_test VERSION 1.0.0)
target_sources(steady_download_test PRIVATE main.cpp)
target_compile_definitions(steady_download_test PRIVATE JUCE_USE_CURL=0 JUCE_WEB_BROWSER=0)
target_link_libraries(steady_download_test PRIVATE juce::juce_core juce::juce_cryptography)
target_compile_features(steady_download_test PRIVATE cxx_std_17)
