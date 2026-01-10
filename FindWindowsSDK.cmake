# FindWindowsSDK.cmake
#
# 在给定的 Windows SDK 安装目录下查找并配置 Windows SDK
#
# 输入变量:
#   WINDOWS_SDK_PATH - Windows SDK 的安装根目录
#
# 输出变量:
#   WindowsSDK_FOUND - 是否找到 Windows SDK
#   WindowsSDK_VERSION - 找到的 Windows SDK 版本
#   WindowsSDK_INCLUDE_DIRS - Windows SDK 包含目录
#   WindowsSDK_LIBRARY_DIRS - Windows SDK 库目录
#   WindowsSDK_LIBRARIES - Windows SDK 静态库列表
#
# 用法:
#   set(WINDOWS_SDK_PATH "C:/Program Files (x86)/Windows Kits/10")
#   find_package(WindowsSDK REQUIRED)

# 检查必需的输入变量
if(NOT WINDOWS_SDK_PATH)
    message(FATAL_ERROR "WINDOWS_SDK_PATH 必须设置为 Windows SDK 的安装目录")
endif()

if(NOT EXISTS "${WINDOWS_SDK_PATH}")
    message(FATAL_ERROR "Windows SDK 路径不存在: ${WINDOWS_SDK_PATH}")
endif()

message(STATUS "查找 Windows SDK 在: ${WINDOWS_SDK_PATH}")

# 查找最新的 SDK 版本
function(find_latest_sdk_version base_path version_list_var)
    set(version_dirs)
    
    # 查找 Include 目录下的版本
    if(EXISTS "${base_path}/Include")
        file(GLOB include_versions LIST_DIRECTORIES true "${base_path}/Include/*")
        foreach(version_path ${include_versions})
            if(IS_DIRECTORY "${version_path}")
                get_filename_component(version_name "${version_path}" NAME)
                if(version_name MATCHES "^[0-9]+\\.[0-9]+\\.[0-9]+\\.[0-9]+$")
                    list(APPEND version_dirs "${version_name}")
                endif()
            endif()
        endforeach()
    endif()
    
    # 按版本号排序（最新的在前）
    if(version_dirs)
        list(SORT version_dirs)
        list(REVERSE version_dirs)
    endif()
    
    set(${version_list_var} ${version_dirs} PARENT_SCOPE)
endfunction()

# 查找所有可用的 SDK 版本
find_latest_sdk_version("${WINDOWS_SDK_PATH}" SDK_VERSIONS)

if(NOT SDK_VERSIONS)
    message(WARNING "在 ${WINDOWS_SDK_PATH} 中未找到 Windows SDK 版本")
    set(WindowsSDK_FOUND FALSE)
    return()
endif()

# 选择最新的版本
list(GET SDK_VERSIONS 0 WindowsSDK_VERSION)
message(STATUS "找到 Windows SDK 版本: ${WindowsSDK_VERSION}")

# 设置包含目录
set(WindowsSDK_INCLUDE_DIRS
    "${WINDOWS_SDK_PATH}/Include/${WindowsSDK_VERSION}/cppwinrt"
    "${WINDOWS_SDK_PATH}/Include/${WindowsSDK_VERSION}/um"
    "${WINDOWS_SDK_PATH}/Include/${WindowsSDK_VERSION}/shared"
    "${WINDOWS_SDK_PATH}/Include/${WindowsSDK_VERSION}/ucrt"
    "${WINDOWS_SDK_PATH}/Include/${WindowsSDK_VERSION}/winrt"
)

# 检查包含目录是否存在
foreach(include_dir ${WindowsSDK_INCLUDE_DIRS})
    if(NOT EXISTS "${include_dir}")
        list(REMOVE_ITEM WindowsSDK_INCLUDE_DIRS "${include_dir}")
    endif()
endforeach()

if(NOT WindowsSDK_INCLUDE_DIRS)
    message(WARNING "未找到有效的 Windows SDK 包含目录")
    set(WindowsSDK_FOUND FALSE)
    return()
endif()

# 根据目标架构设置库目录
#if(CMAKE_SIZEOF_VOID_P EQUAL 8)
#    set(TARGET_ARCH "x64")
#else()
#    set(TARGET_ARCH "x86")
#endif()

message(STATUS "目标架构: ${WINDOWS_SDK_TARGET_ARCH}")

# 设置库目录
set(WindowsSDK_LIBRARY_DIRS
    "${WINDOWS_SDK_PATH}/Lib/${WindowsSDK_VERSION}/um/${WINDOWS_SDK_TARGET_ARCH}"
    "${WINDOWS_SDK_PATH}/Lib/${WindowsSDK_VERSION}/ucrt/${WINDOWS_SDK_TARGET_ARCH}"
)

# 检查库目录是否存在
foreach(library_dir ${WindowsSDK_LIBRARY_DIRS})
    if(NOT EXISTS "${library_dir}")
        list(REMOVE_ITEM WindowsSDK_LIBRARY_DIRS "${library_dir}")
    endif()
endforeach()

if(NOT WindowsSDK_LIBRARY_DIRS)
    message(WARNING "未找到有效的 Windows SDK 库目录")
    set(WindowsSDK_FOUND FALSE)
    return()
endif()

# 查找库文件
set(WindowsSDK_LIBRARIES)
# 常见的 Windows SDK 静态库
set(common_libs
    kernel32
    user32
    gdi32
    Gdi32
    winspool
    comdlg32
    advapi32
    shell32
    ole32
    oleaut32
    uuid
    odbc32
    odbccp32
    mincore
)

# UCRT 库
set(ucrt_libs
    ucrt
    vcruntime
)

set(other_libs
    windowsapp)

foreach(lib_dir ${WindowsSDK_LIBRARY_DIRS})
    foreach(lib_name ${common_libs} ${ucrt_libs} ${other_libs})
        set(lib_path "${lib_dir}/${lib_name}.lib")
        if(EXISTS "${lib_path}")
            list(APPEND WindowsSDK_LIBRARIES "${lib_path}")
        endif()
    endforeach()
endforeach()

# 创建导入目标
if(NOT TARGET WindowsSDK::WindowsSDK)
    add_library(WindowsSDK::WindowsSDK INTERFACE IMPORTED)
    
    set_target_properties(WindowsSDK::WindowsSDK PROPERTIES
        INTERFACE_INCLUDE_DIRECTORIES "${WindowsSDK_INCLUDE_DIRS}"
        INTERFACE_LINK_DIRECTORIES "${WindowsSDK_LIBRARY_DIRS}"
    )
    
    # 添加编译定义
    target_compile_definitions(WindowsSDK::WindowsSDK INTERFACE
        WIN32_LEAN_AND_MEAN
        NOMINMAX
    )
    
    # 如果找到了具体的库文件，直接链接它们
    if(WindowsSDK_LIBRARIES)
        target_link_libraries(WindowsSDK::WindowsSDK INTERFACE ${WindowsSDK_LIBRARIES})
    endif()
endif()

# 设置找到标志
set(WindowsSDK_FOUND TRUE)

# 输出总结信息
message(STATUS "Windows SDK 配置完成:")
message(STATUS "  版本: ${WindowsSDK_VERSION}")
message(STATUS "  包含目录: ${WindowsSDK_INCLUDE_DIRS}")
message(STATUS "  库目录: ${WindowsSDK_LIBRARY_DIRS}")
if(WindowsSDK_LIBRARIES)
    message(STATUS "  找到的库: ${WindowsSDK_LIBRARIES}")
endif()

# 处理 find_package 标准参数
include(FindPackageHandleStandardArgs)
find_package_handle_standard_args(WindowsSDK
    FOUND_VAR WindowsSDK_FOUND
    REQUIRED_VARS 
        WindowsSDK_INCLUDE_DIRS
        WindowsSDK_LIBRARY_DIRS
        WindowsSDK_VERSION
    VERSION_VAR WindowsSDK_VERSION
)