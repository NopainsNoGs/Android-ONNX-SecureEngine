cmake_minimum_required(VERSION 3.22.1)
project("secureaiengine")

# 1. 告诉系统：说明书 (头文件) 在哪
include_directories(${CMAKE_SOURCE_DIR}/onnx/headers)

# 2. 告诉系统：预编译的实体工厂 (.so) 在哪
# ${ANDROID_ABI} 是个极其聪明的变量，编译 arm64 手机时它就是 arm64-v8a
set(ORT_LIB_DIR ${CMAKE_SOURCE_DIR}/../jniLibs/${ANDROID_ABI})
add_library(onnxruntime SHARED IMPORTED)
set_target_properties(onnxruntime PROPERTIES IMPORTED_LOCATION ${ORT_LIB_DIR}/libonnxruntime.so)

# 3. 把咱们自己写的 C++ 代码，和 JNI 桥接文件，烧制成底层的 libsecureaiengine.so
add_library(${CMAKE_PROJECT_NAME} SHARED
        native-lib.cpp
        secure_onnx_engine.cpp) # <-- 你的核心引擎被加进来了！

# 4. 灵魂绑定：把系统日志库(log)和微软引擎(onnxruntime)绑在咱们的库上
target_link_libraries(${CMAKE_PROJECT_NAME}
        android
        log
        onnxruntime)
