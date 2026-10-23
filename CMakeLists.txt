# For more information about using CMake with Android Studio, read the
# documentation: https://d.android.com/studio/projects/add-native-code.html.
# For more examples on how to use CMake, see https://github.com/android/ndk-samples.

# Sets the minimum CMake version required for this project.
cmake_minimum_required(VERSION 3.22.1)

#if(ANDROID)
#    # Apply 16kb page alignment to all shared library targets
#    set(CMAKE_SHARED_LINKER_FLAGS "${CMAKE_SHARED_LINKER_FLAGS} -Wl,-z,max-page-size=16384")
#endif()

# Declares the project name. The project name can be accessed via ${ PROJECT_NAME},
# Since this is the top level CMakeLists.txt, the project name is also accessible
# with ${CMAKE_PROJECT_NAME} (both CMake variables are in-sync within the top level
# build script scope).
project("MaestroVedicMath")

set(CMAKE_CXX_STANDARD 17)
add_compile_definitions(BOOST_ERROR_CODE_HEADER_ONLY)

#set(PLATFORM_WINDOWS)
add_compile_definitions(PLATFORM_WINDOWS)
add_compile_definitions(_WIN32_WINNT=0x0601)

if(MSVC)
    add_compile_options(/bigobj)
endif()

#-DCMAKE_TOOLCHAIN_FILE=build/build/Debug/generators/conan_toolchain.cmake

#find_package(PkgConfig REQUIRED)
find_package(raylib REQUIRED)
find_package(OpenSSL REQUIRED)
find_package(cryptopp REQUIRED)
find_package(boost REQUIRED)
find_package(Threads REQUIRED)
find_package(stb REQUIRED)
find_package( miniaudio REQUIRED )

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_DEBUG "${PROJECT_SOURCE_DIR}")
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_RELEASE "${PROJECT_SOURCE_DIR}")

#set(CMAKE_SHARED_LINKER_FLAGS "${CMAKE_SHARED_LINKER_FLAGS} -u ANativeActivity_onCreate")

include_directories(
        #C:/Users/kresi/AppData/Local/Android/Sdk/ndk/27.0.12077973/sources/android/native_app_glue
        template/helpers
        template/rlcontrols
        ${raylib_INCLUDE_DIRS}
        ${stb_INCLUDE_DIRS}
        ${OpenSSL_INCLUDE_DIRS}
        ${cryptopp_INCLUDE_DIRS}
        ${Boost_INCLUDE_DIR}
        ${miniaudio_INCLUDE_DIR}
)

# Creates and names a library, sets it as either STATIC
# or SHARED, and provides the relative paths to its source code.
# You can define multiple libraries, and CMake builds them for you.
# Gradle automatically packages shared libraries with your APK.
#
# In this top level CMakeLists.txt, ${CMAKE_PROJECT_NAME} is used to define
# the target library name; in the sub-module's CMakeLists.txt, ${PROJECT_NAME}
# is preferred for the same purpose.
#
# In order to load a library into your app from Java/Kotlin, you must call
# System.loadLibrary() and pass the name of the library defined here;
# for GameActivity/NativeActivity derived applications, the same library name must be
# used in the AndroidManifest.xml file.
add_executable(${CMAKE_PROJECT_NAME}
        # List C/C++ source files with relative paths to this CMakeLists.txt.
        main.cpp
        MainScreenRenderer.cpp
        GameNetLink.cpp
        template/winsrc/DeviceEnumerator.cpp
        template/helpers/helpers.cpp
        #template/helpers/native-lib.cpp
        template/helpers/FileLoader.cpp
        template/helpers/crypttxt.cpp
        template/helpers/NetLink.cpp
        template/rlcontrols/ScreenRenderer.cpp
        template/rlcontrols/RLListBrowser.cpp
        template/rlcontrols/RLPage.cpp
)

if(WIN32)
    enable_language(RC)
    target_sources(${CMAKE_PROJECT_NAME} PRIVATE MaestroVedicMath.rc)
    target_include_directories(${CMAKE_PROJECT_NAME} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/assets")
endif()


#############################
# remove console window
set_target_properties(${CMAKE_PROJECT_NAME} PROPERTIES
        WIN32_EXECUTABLE TRUE
)
if(MSVC)
    target_link_options(${CMAKE_PROJECT_NAME} PRIVATE
            /ENTRY:mainCRTStartup
    )
endif()
#############################

# Specifies libraries CMake should link to your target library. You
# can link libraries from various origins, such as libraries defined in this
# build script, prebuilt third-party libraries, or Android system libraries.
target_link_libraries(${CMAKE_PROJECT_NAME}
        # List libraries link to the target library
        raylib
        cryptopp::cryptopp
        #miniaudio::miniaudio
        boost::boost
        openssl::openssl
        Threads::Threads
        ws2_32
        iphlpapi
        #android
        #log
        #GLESv2 EGL
)

include(CTest)
if(BUILD_TESTING)
    add_executable(NetLinkIntegrationTests
            template/tests/NetLinkIntegrationTests.cpp
            template/helpers/NetLink.cpp
    )
    target_include_directories(NetLinkIntegrationTests PRIVATE template/helpers)
    target_link_libraries(NetLinkIntegrationTests
            boost::boost
            openssl::openssl
            Threads::Threads
            ws2_32
            iphlpapi
    )
    add_test(NAME NetLinkIntegrationTests COMMAND NetLinkIntegrationTests)
    include(template/tests/ScrollbarTests.cmake)
    target_sources(XMLProgressTests PRIVATE GameNetLink.cpp)
    add_executable(GameNetLinkTests tests/GameNetLinkTests.cpp GameNetLink.cpp template/helpers/NetLink.cpp)
    target_include_directories(GameNetLinkTests PRIVATE "${PROJECT_SOURCE_DIR}")
    target_link_libraries(GameNetLinkTests PRIVATE boost::boost openssl::openssl Threads::Threads ws2_32 iphlpapi)
    add_test(NAME GameNetLinkTests COMMAND GameNetLinkTests)
    set_tests_properties(GameNetLinkTests PROPERTIES TIMEOUT 60)
    add_executable(GameHighScoresTests tests/GameHighScoresTests.cpp template/helpers/NetLink.cpp)
    target_include_directories(GameHighScoresTests PRIVATE "${PROJECT_SOURCE_DIR}")
    target_link_libraries(GameHighScoresTests PRIVATE boost::boost openssl::openssl Threads::Threads ws2_32 iphlpapi)
    add_test(NAME GameHighScoresTests COMMAND GameHighScoresTests)
    add_executable(NetLinkLocalOptionsTests tests/NetLinkLocalOptionsTests.cpp template/helpers/NetLink.cpp)
    target_link_libraries(NetLinkLocalOptionsTests PRIVATE boost::boost openssl::openssl Threads::Threads ws2_32 iphlpapi)
    add_test(NAME NetLinkLocalOptionsTests COMMAND NetLinkLocalOptionsTests)
    set_tests_properties(NetLinkLocalOptionsTests PROPERTIES TIMEOUT 30)
    add_executable(PlayParamsDialogTests
            tests/PlayParamsDialogTests.cpp
            GameNetLink.cpp
            template/helpers/helpers.cpp
            template/helpers/FileLoader.cpp
            template/helpers/crypttxt.cpp
            template/helpers/NetLink.cpp
            template/rlcontrols/RLListBrowser.cpp
            template/rlcontrols/RLPage.cpp
            template/rlcontrols/ScreenRenderer.cpp
            template/winsrc/DeviceEnumerator.cpp
    )
    target_include_directories(PlayParamsDialogTests PRIVATE "${PROJECT_SOURCE_DIR}")
    target_link_libraries(PlayParamsDialogTests PRIVATE raylib cryptopp::cryptopp boost::boost openssl::openssl Threads::Threads ws2_32 iphlpapi)
    add_test(NAME PlayParamsDialogTests COMMAND PlayParamsDialogTests)
    set_tests_properties(PlayParamsDialogTests PROPERTIES WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}" TIMEOUT 60)
endif()
