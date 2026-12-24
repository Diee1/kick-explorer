cmake_minimum_required(VERSION 3.24)
project(KickExplorer VERSION 0.9.0 LANGUAGES C CXX)

option(KX_PLUGIN "Build the plugin (the first time, it downloads JUCE and the WebView2 SDK)" ON)
option(KX_COPY_PLUGIN "Copy the VST3 to the user's folder (%LOCALAPPDATA%/Programs/Common/VST3) after building" OFF)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(MSVC)
  # the C++ runtime goes inside the plugin: that way it works on a freshly installed Windows
  set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
  add_compile_options(/utf-8 /MP)
endif()

enable_testing()
add_subdirectory(engine)   # the synthesizer and the parameter table, without JUCE

if(KX_PLUGIN)
  include(FetchContent)
  # the WebView2 SDK, which shows the interface on Windows. JUCE looks for a folder with this name in JUCE_WEBVIEW2_PACKAGE_LOCATION
  if(WIN32 AND NOT JUCE_WEBVIEW2_PACKAGE_LOCATION)
    set(JUCE_WEBVIEW2_PACKAGE_LOCATION "${FETCHCONTENT_BASE_DIR}/nuget")
    FetchContent_Declare(webview2
      URL https://www.nuget.org/api/v2/package/Microsoft.Web.WebView2/1.0.3485.44
      URL_HASH SHA256=bc09150b179246ac90189649b13be8e6b11b3ac200e817e18df106e1f3cf489e
      DOWNLOAD_NAME webview2.zip
      SOURCE_DIR "${JUCE_WEBVIEW2_PACKAGE_LOCATION}/Microsoft.Web.WebView2.1.0.3485.44")
    FetchContent_MakeAvailable(webview2)
  endif()
  # JUCE 9.0.4. To use a copy you already have: -DFETCHCONTENT_SOURCE_DIR_JUCE=path/to/JUCE
  FetchContent_Declare(JUCE URL https://github.com/juce-framework/JUCE/archive/454fe891acc8204f99f4ef1e3a28c84b1a4da145.zip)
  FetchContent_MakeAvailable(JUCE)
  add_subdirectory(plugin)
endif()

add_subdirectory(tests)
