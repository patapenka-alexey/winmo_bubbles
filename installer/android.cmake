set(APK_OUTPUT_DIR ${CMAKE_CURRENT_BINARY_DIR}/apk)

if(NOT DEFINED JAVA_HOME)
    if(DEFINED ENV{JAVA_HOME})
        set(JAVA_HOME $ENV{JAVA_HOME})
    else()
        find_package(Java QUIET)
        if(Java_JAVA_EXECUTABLE)
            get_filename_component(_java_bin_dir "${Java_JAVA_EXECUTABLE}" DIRECTORY)
            get_filename_component(JAVA_HOME "${_java_bin_dir}" DIRECTORY)
            message(STATUS "Auto-detected JAVA_HOME: ${JAVA_HOME}")
        else()
            message(FATAL_ERROR "JAVA_HOME is required to build Android APK. "
                "Set it via -DJAVA_HOME=/path/to/jdk or the JAVA_HOME environment variable.")
        endif()
    endif()
endif()

if(NOT DEFINED ANDROID_SDK_ROOT)
    if(DEFINED ENV{ANDROID_SDK_ROOT})
        set(ANDROID_SDK_ROOT $ENV{ANDROID_SDK_ROOT})
    else()
        message(FATAL_ERROR "ANDROID_SDK_ROOT is required to build Android APK. "
            "Set it via -DANDROID_SDK_ROOT=/path/to/Sdk or the ANDROID_SDK_ROOT environment variable.")
    endif()
endif()

string(TOLOWER "${CMAKE_BUILD_TYPE}" _apk_build_type)
string(SUBSTRING "${CMAKE_BUILD_TYPE}" 0 1 _apk_build_type_first)
string(TOLOWER "${_apk_build_type_first}" _apk_build_type_first_lower)
string(SUBSTRING "${CMAKE_BUILD_TYPE}" 1 -1 _apk_build_type_rest)
string(TOLOWER "${_apk_build_type_rest}" _apk_build_type_rest_lower)
# Gradle target is camelCase: assembleDebug, assembleRelease
set(_gradle_target "assemble${_apk_build_type_first}${_apk_build_type_rest}")

set(APK_PROJECT_DIR ${CMAKE_SOURCE_DIR}/android/android-project)
set(APK_SRC_PATH ${APK_PROJECT_DIR}/app/build/outputs/apk/${_apk_build_type}/app-${_apk_build_type}.apk)

add_custom_target(APK
    COMMAND ${CMAKE_COMMAND} -E make_directory ${APK_OUTPUT_DIR}
    COMMAND ${CMAKE_COMMAND} -E env
        JAVA_HOME=${JAVA_HOME}
        ANDROID_SDK_ROOT=${ANDROID_SDK_ROOT}
        ${APK_PROJECT_DIR}/gradlew ${_gradle_target}
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${APK_SRC_PATH}
        ${APK_OUTPUT_DIR}/${PROJECT_NAME}-${PROJECT_VERSION}-${ANDROID_ABI}.apk
    WORKING_DIRECTORY ${APK_PROJECT_DIR}
    COMMENT "-- Building Android APK (${CMAKE_BUILD_TYPE}) for ${ANDROID_ABI}"
)

add_custom_target(installer)
add_dependencies(installer APK)
