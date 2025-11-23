cmake_minimum_required(VERSION 3.10)
project(BuggyFix LANGUAGES CXX)

# 设置C++标准
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# 添加可执行文件
add_executable(buggy buggy.cxx)

# 链接线程库
if(WIN32)
    target_link_libraries(buggy PRIVATE ${CMAKE_THREAD_LIBS_INIT})
else()
    target_link_libraries(buggy PRIVATE pthread)
endif()