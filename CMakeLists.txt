cmake_minimum_required(VERSION 3.10.0)

set(CMAKE_CXX_VERSION_REQUIRED ON)
set(CMAKE_CXX_VERSION 20)

# CMake 调试
# set(CMAKE_VERBOSE_MAKEFILE ON)

add_compile_options(/utf-8 /std:c++latest /ZW:nostdlib /EHsc /AI"C:\\Windows\\System32\\WinMetadata" /permissive-) #/Zc:preprocessor
set(CMAKE_VS_WINDOWS_TARGET_PLATFORM_VERSION "10.0.26100.0")

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/bin)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/bin)
set(CMAKE_MODULE_PATH ${CMAKE_CURRENT_SOURCE_DIR} ${CMAKE_MODULE_PATH})

set(WINDOWS_SDK_PATH "D:/data_and_kits/Windows Kits/10")
set(WINDOWS_SDK_TARGET_ARCH "x64")
find_package(WindowsSDK)

include_directories(${WindowsSDK_INCLUDE_DIRS} ${CMAKE_CURRENT_SOURCE_DIR}/src)

project(PlaneWar VERSION 0.1.0 LANGUAGES C CXX)

# 定义资源文件
set(RESOURCE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/assets)
file(GLOB_RECURSE RESOURCES 
    "${RESOURCE_DIR}/*.png" 
    "${RESOURCE_DIR}/*.jpg" 
    "${RESOURCE_DIR}/*.jpeg" 
    "${RESOURCE_DIR}/*.bmp" 
    "${RESOURCE_DIR}/*.wav" 
    "${RESOURCE_DIR}/*.mp3" 
    "${RESOURCE_DIR}/*.ogg")

# 资源嵌入函数
function(embed_resources target)
    set(RESOURCE_FILES "")
    foreach(RESOURCE ${RESOURCES})
        # 获取资源相对路径
        file(RELATIVE_PATH RESOURCE_REL_PATH ${CMAKE_CURRENT_SOURCE_DIR} ${RESOURCE})
        
        # 生成资源标识符
        string(REPLACE "." "_" RESOURCE_ID ${RESOURCE_REL_PATH})
        string(REPLACE "/" "_" RESOURCE_ID ${RESOURCE_ID})
        string(TOUPPER ${RESOURCE_ID} RESOURCE_ID)
        
        # 生成资源头文件
        set(RESOURCE_HEADER ${CMAKE_CURRENT_BINARY_DIR}/resources/${RESOURCE_ID}.h)
        file(MAKE_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/resources)
        
        # 读取资源文件内容
        file(READ ${RESOURCE} RESOURCE_CONTENT HEX)
        string(LENGTH ${RESOURCE_CONTENT} RESOURCE_LENGTH)
        math(EXPR RESOURCE_LENGTH "${RESOURCE_LENGTH} / 2")
        
        # 生成C++数组
        set(ARRAY_CONTENT "")
        string(REGEX REPLACE "([0-9a-f][0-9a-f])" "0x\1, " ARRAY_CONTENT ${RESOURCE_CONTENT})
        string(REGEX REPLACE ", $" "" ARRAY_CONTENT ${ARRAY_CONTENT})
        
        # 写入资源头文件
        file(WRITE ${RESOURCE_HEADER} "#pragma once\n\nextern const unsigned char ${RESOURCE_ID}[];\nextern const size_t ${RESOURCE_ID}_SIZE;\n")
        
        # 生成资源源文件
        set(RESOURCE_SOURCE ${CMAKE_CURRENT_BINARY_DIR}/resources/${RESOURCE_ID}.cpp)
        file(WRITE ${RESOURCE_SOURCE} "#include \"${RESOURCE_HEADER}\"\n\nconst unsigned char ${RESOURCE_ID}[] = { ${ARRAY_CONTENT} };\nconst size_t ${RESOURCE_ID}_SIZE = ${RESOURCE_LENGTH};\n")
        
        # 添加到资源文件列表
        list(APPEND RESOURCE_FILES ${RESOURCE_SOURCE})
    endforeach()
    
    # 只有当有资源文件时才创建资源库
    if(RESOURCE_FILES)
        # 创建资源库
        add_library(resources STATIC ${RESOURCE_FILES})
        target_include_directories(resources PUBLIC ${CMAKE_CURRENT_BINARY_DIR}/resources)
        
        # 链接到目标
        target_link_libraries(${target} resources)
    endif()
endfunction()

file(GLOB_RECURSE SOURCES 
    "src/*.cpp" "src/*.ixx")
set(PlaneWar_SRC ${SOURCES})
#add_executable(PlaneWar WIN32 src/main.cpp ${SOURCES})
add_executable(PlaneWar WIN32
    ${PlaneWar_SRC})
add_definitions(-D_UNICODE -DUNICODE -DSTAR_SURVIVOR_DEBUG)
target_link_libraries(PlaneWar WindowsSDK::WindowsSDK)
target_compile_definitions(PlaneWar PUBLIC -D_UNICODE -DUNICODE -DSTAR_SURVIVOR_DEBUG)
#target_precompile_headers(PlaneWar PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src/pch.h)
target_include_directories(PlaneWar PUBLIC ${WindowsSDK_INCLUDE_DIRS} ${CMAKE_CURRENT_SOURCE_DIR}/src)

# 嵌入资源
embed_resources(PlaneWar)

# 为MSVC添加清单
#set(MANIFEST "${CMAKE_CURRENT_SOURCE_DIR}/app.manifest")
#set_source_files_properties(${MANIFEST} PROPERTIES
#    VS_TOOL_OVERRIDE "Manifest"
#)
#target_sources(PlaneWar PRIVATE ${MANIFEST})
#target_sources(PlaneWar PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/package.appxmanifest")
#set_source_files_properties(
#            ${CMAKE_CURRENT_SOURCE_DIR}/package.appxmanifest
#            PROPERTIES
#            VS_DEPLOYMENT_CONTENT 1
#            VS_DEPLOYMENT_LOCATION "."
#        )

include(CTest)
enable_testing()

# 最小复现测试目标（C2079 bug 减法测试）
add_executable(Test
    testproject/test/main.cpp)

set(CPACK_PROJECT_NAME ${PROJECT_NAME})
set(CPACK_PROJECT_VERSION ${PROJECT_VERSION})
include(CPack)
