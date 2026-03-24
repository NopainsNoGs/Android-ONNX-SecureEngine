#ifndef SECURE_ONNX_ENGINE_H
#define SECURE_ONNX_ENGINE_H

#include <vector>
#include <string>
// 引入 ONNX Runtime 的标准 C++ 头文件
#include <onnxruntime_cxx_api.h>

class SecureONNXEngine {
public:
    // 构造函数：初始化 Ort 环境和 Session
    SecureONNXEngine(const std::string& model_path);
    ~SecureONNXEngine(); // 析构函数

    // 【核心接口】执行推理
    // 输入一个数字，返回一个数字
    float RunInference(float input_value);

private:
    // 【安全接口】内部使用的内存加密/解密函数 (异或 XOR)
    // 算法是你的不可替代性体现
    void EncryptDecryptMemory(float* raw_ptr, int float_count);

    // ONNX Runtime 的核心对象
    Ort::Env* env_;
    Ort::Session* session_;
    Ort::SessionOptions session_options_;

    // 硬核加密钥匙 (工业界通常藏在更深的地方)
    const char secret_key_ = 0x5A; 
};

#endif // SECURE_ONNX_ENGINE_H
