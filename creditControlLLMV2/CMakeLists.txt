cmake_minimum_required(VERSION 3.16)
project(creditControlLLM)
include_directories(.)
set(CMAKE_CXX_STANDARD 14)

#设置rknn
set(RKNN_API_PATH ${CMAKE_SOURCE_DIR}/include/rkllm-runtime/Linux/librkllm_api)
set(LIB_ARCH aarch64)
set(RKNN_RT_LIB ${RKNN_API_PATH}/${LIB_ARCH}/librkllmrt.so)
include_directories(${RKNN_API_PATH}/include)
message(${CMAKE_SOURCE_DIR})
message("current success")
add_executable(creditControlLLM
#        src/run.cpp
        src/test.cpp
        src/llmModel.cpp
        src/signalFunc.cpp
        src/Logger.cpp
        src/llmModelV2.cpp src/llmModelV2.h)

target_link_libraries(
        creditControlLLM
        ${RKNN_RT_LIB}

)

