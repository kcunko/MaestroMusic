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
project("MaestroMusic")

if(CMAKE_TOOLCHAIN_FILE)
    message(VERBOSE "Using the toolchain at ${CMAKE_TOOLCHAIN_FILE}")
endif()

set(CMAKE_CXX_STANDARD 17)
add_compile_definitions(BOOST_ERROR_CODE_HEADER_ONLY)

if(WIN32)
    add_compile_definitions(PLATFORM_WINDOWS _WIN32_WINNT=0x0601)
elseif(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    add_compile_definitions(PLATFORM_LINUX)
endif()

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
include(template/helpers/Miniaudio.cmake)
find_package(ffmpeg CONFIG REQUIRED)
find_package(OpenCV CONFIG REQUIRED)
find_package(CURL CONFIG REQUIRED)
find_package(qr-code-generator CONFIG REQUIRED)
find_package(lunasvg CONFIG REQUIRED)
find_package(LibArchive CONFIG REQUIRED)

include(cmake/Verovio.cmake)
include(cmake/BasicPitch.cmake)
include(CTest)
include(cmake/Sfizz.cmake)

if(NOT DEFINED CMAKE_RUNTIME_OUTPUT_DIRECTORY_DEBUG)
    set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_DEBUG "${PROJECT_SOURCE_DIR}")
endif()
if(NOT DEFINED CMAKE_RUNTIME_OUTPUT_DIRECTORY_RELEASE)
    set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_RELEASE "${PROJECT_SOURCE_DIR}")
endif()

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
        RLAudioPlaygroundPage.cpp
        template/helpers/AudioInputAnalysis.cpp
        template/helpers/AudioMonitor.cpp
        template/helpers/LiveScore.cpp
        template/helpers/VerovioScoreRenderer.cpp
        template/helpers/AudioInput.cpp
        template/helpers/AudioRecording.cpp
        template/helpers/AudioRecordingAnalysis.cpp
        template/helpers/PlaybackSequence.cpp
        template/helpers/SfizzPlayback.cpp
        template/helpers/InstrumentLibrary.cpp
        template/helpers/NetLinkHttps.cpp
        template/helpers/LocalVideoDevices.cpp
        template/helpers/FFmpegVideoCapture.cpp
        template/helpers/CameraPreview.cpp
        template/helpers/helpers.cpp
        #template/helpers/native-lib.cpp
        template/helpers/FileLoader.cpp
        template/helpers/crypttxt.cpp
        template/helpers/NetLink.cpp
        template/rlcontrols/ScreenRenderer.cpp
        template/rlcontrols/RLListBrowser.cpp
        template/rlcontrols/RLPage.cpp
        template/rlcontrols/RLAudioInCrontrol.cpp
        template/rlcontrols/RLVideoStream.cpp
        template/rlcontrols/RLScoreStaff.cpp
        template/rlcontrols/RLInstrumentLibraryDialog.cpp
)

if(WIN32)
    enable_language(RC)
    target_sources(${CMAKE_PROJECT_NAME} PRIVATE MaestroMusic.rc template/winsrc/DeviceEnumerator.cpp)
    target_link_libraries(${CMAKE_PROJECT_NAME} ws2_32 iphlpapi shell32)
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
        MaestroMiniaudio
        miniaudio::miniaudio
        boost::boost
        openssl::openssl
        ffmpeg::ffmpeg
        MaestroBasicPitch
        opencv_core
        opencv_imgproc
        CURL::libcurl
        LibArchive::LibArchive
        sfizz::static
        qr-code-generator::qr-code-generator
        verovio
        lunasvg::lunasvg
        Threads::Threads
        #android
        #log
        #GLESv2 EGL
)
maestro_copy_verovio(${CMAKE_PROJECT_NAME})
maestro_stage_onnxruntime(${CMAKE_PROJECT_NAME})
maestro_stage_instruments(${CMAKE_PROJECT_NAME})

if(BUILD_TESTING)
    add_executable(ScorePlaybackTests tests/ScorePlaybackTests.cpp
        template/helpers/PlaybackSequence.cpp template/helpers/LiveScore.cpp
        template/helpers/SfizzPlayback.cpp template/helpers/InstrumentLibrary.cpp template/helpers/NetLinkHttps.cpp)
    target_link_libraries(ScorePlaybackTests PRIVATE boost::boost cryptopp::cryptopp
        sfizz::static LibArchive::LibArchive CURL::libcurl Threads::Threads)
    set_target_properties(ScorePlaybackTests PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY_DEBUG "${CMAKE_CURRENT_BINARY_DIR}/tests"
        RUNTIME_OUTPUT_DIRECTORY_RELEASE "${CMAKE_CURRENT_BINARY_DIR}/tests")
    add_test(NAME ScorePlayback COMMAND ScorePlaybackTests "${PROJECT_SOURCE_DIR}/assets/UprightPianoKW-small.7z")
    set_tests_properties(ScorePlayback PROPERTIES TIMEOUT 45)

    add_executable(BasicPitchTests tests/BasicPitchTests.cpp)
    target_link_libraries(BasicPitchTests PRIVATE MaestroBasicPitch)
    maestro_stage_onnxruntime(BasicPitchTests)
    add_test(NAME BasicPitch COMMAND BasicPitchTests)
    set_tests_properties(BasicPitch PROPERTIES TIMEOUT 60)
    add_executable(BasicPitchBenchmark tests/BasicPitchBenchmark.cpp)
    target_link_libraries(BasicPitchBenchmark PRIVATE MaestroBasicPitch)
    if(WIN32)
        target_link_libraries(BasicPitchBenchmark PRIVATE psapi)
    endif()
    maestro_stage_onnxruntime(BasicPitchBenchmark)
    foreach(target BasicPitchTests BasicPitchBenchmark)
        set_target_properties(${target} PROPERTIES
            RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/tests"
            RUNTIME_OUTPUT_DIRECTORY_DEBUG "${CMAKE_CURRENT_BINARY_DIR}/tests"
            RUNTIME_OUTPUT_DIRECTORY_RELEASE "${CMAKE_CURRENT_BINARY_DIR}/tests")
    endforeach()
    set(MAESTRO_BASIC_PITCH_REFERENCE_PYTHON "" CACHE FILEPATH "Python with Spotify Basic Pitch 0.4.0 for parity tests")
    if(MAESTRO_BASIC_PITCH_REFERENCE_PYTHON)
        add_test(NAME BasicPitchPythonParity
            COMMAND "${MAESTRO_BASIC_PITCH_REFERENCE_PYTHON}" "${PROJECT_SOURCE_DIR}/tests/BasicPitchReference.py"
                "$<TARGET_FILE:BasicPitchTests>" "${basic_pitch_model}")
        set_tests_properties(BasicPitchPythonParity PROPERTIES TIMEOUT 180)
    endif()

    add_executable(AudioInputAnalysisTests
        tests/AudioInputAnalysisTests.cpp
        template/helpers/AudioInputAnalysis.cpp
    )
    target_link_libraries(AudioInputAnalysisTests PRIVATE ffmpeg::avutil)
    set_target_properties(AudioInputAnalysisTests PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/tests"
        RUNTIME_OUTPUT_DIRECTORY_DEBUG "${CMAKE_CURRENT_BINARY_DIR}/tests"
        RUNTIME_OUTPUT_DIRECTORY_RELEASE "${CMAKE_CURRENT_BINARY_DIR}/tests"
    )
    add_test(NAME AudioInputAnalysis COMMAND AudioInputAnalysisTests)

    add_executable(LiveScoreTests
        tests/LiveScoreTests.cpp
        template/helpers/LiveScore.cpp
        template/helpers/VerovioScoreRenderer.cpp
    )
    target_link_libraries(LiveScoreTests PRIVATE verovio lunasvg::lunasvg Threads::Threads)
    set_target_properties(LiveScoreTests PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY_DEBUG "${CMAKE_CURRENT_BINARY_DIR}/tests"
        RUNTIME_OUTPUT_DIRECTORY_RELEASE "${CMAKE_CURRENT_BINARY_DIR}/tests"
    )
    maestro_copy_verovio(LiveScoreTests)
    add_test(NAME LiveScore COMMAND LiveScoreTests)
    set_tests_properties(LiveScore PROPERTIES WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}")

    add_executable(StreamMediaTests
        tests/StreamMediaTests.cpp
        template/helpers/AudioInput.cpp
        template/helpers/AudioMonitor.cpp
        template/helpers/AudioRecording.cpp
        template/helpers/AudioRecordingAnalysis.cpp
        template/helpers/PlaybackSequence.cpp
        template/helpers/SfizzPlayback.cpp
        template/helpers/AudioInputAnalysis.cpp
        template/helpers/LiveScore.cpp
        template/helpers/FFmpegVideoCapture.cpp
    )
    target_link_libraries(StreamMediaTests PRIVATE MaestroMiniaudio MaestroBasicPitch ffmpeg::ffmpeg opencv_core
        boost::boost sfizz::static)
    maestro_stage_onnxruntime(StreamMediaTests)
    if(WIN32)
        target_link_libraries(StreamMediaTests PRIVATE shell32 ole32)
    endif()
    set_target_properties(StreamMediaTests PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY_DEBUG "${CMAKE_CURRENT_BINARY_DIR}/tests"
        RUNTIME_OUTPUT_DIRECTORY_RELEASE "${CMAKE_CURRENT_BINARY_DIR}/tests"
    )
    add_test(NAME StreamMedia COMMAND StreamMediaTests)

    add_executable(StreamLayoutTests
        tests/StreamLayoutTests.cpp
        template/helpers/AudioInputAnalysis.cpp
        template/helpers/LiveScore.cpp
        template/helpers/VerovioScoreRenderer.cpp
        template/helpers/CameraPreview.cpp
        template/helpers/FFmpegVideoCapture.cpp
        template/helpers/helpers.cpp
        template/helpers/FileLoader.cpp
        template/helpers/crypttxt.cpp
        template/rlcontrols/RLAudioInCrontrol.cpp
        template/rlcontrols/RLScoreStaff.cpp
        template/rlcontrols/RLVideoStream.cpp
    )
    target_link_libraries(StreamLayoutTests PRIVATE
        raylib MaestroMiniaudio ffmpeg::ffmpeg opencv_core opencv_imgproc verovio lunasvg::lunasvg
        cryptopp::cryptopp openssl::openssl boost::boost Threads::Threads)
    if(WIN32)
        target_sources(StreamLayoutTests PRIVATE template/winsrc/DeviceEnumerator.cpp)
        target_link_libraries(StreamLayoutTests PRIVATE ws2_32 iphlpapi)
    endif()
    set_target_properties(StreamLayoutTests PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY_DEBUG "${CMAKE_CURRENT_BINARY_DIR}/tests"
        RUNTIME_OUTPUT_DIRECTORY_RELEASE "${CMAKE_CURRENT_BINARY_DIR}/tests")
    maestro_copy_verovio(StreamLayoutTests)
    add_test(NAME StreamLayout COMMAND StreamLayoutTests)
    set_tests_properties(StreamLayout PROPERTIES WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}" TIMEOUT 20)
endif()
