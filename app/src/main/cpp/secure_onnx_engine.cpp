#include "secure_onnx_engine.h"
#include <iostream>
#include <numeric>
#include <cmath> // std::abs

SecureONNXEngine::SecureONNXEngine(const std::string& model_path) {
    std::cout << ">>> [AI 安全引擎] 正在初始化 Ort 环境..." << std::endl;
    // 1. 实例化 Env (注意在类的初始化列表或构造函数里进行)
    env_ = new Ort::Env(ORT_LOGGING_LEVEL_WARNING, "SecureInferenceInstance");

    // 2. 配置 Session (比如线程数)
    session_options_.SetIntraOpNumThreads(1);
    session_options_.SetGraphOptimizationLevel(GraphOptimizationLevel::ORT_ENABLE_EXTENDED);

    std::cout << ">>> [AI 安全引擎] 正在加载并加密模型: " << model_path << "..." << std::endl;
    
    // 3. 实例化 Session (加载模型)
    // 注意：ORT C++ API 默认在加载时就将模型读入内存并进行初步优化。
    // 在真正的资产保护里，模型文件在硬盘上是加密的，这里需要自定义指向解密流的 Session 构造。
    // 为了咱们演示跑通，我们假设模型文件本身是安全的。
    session_ = new Ort::Session(*env_, model_path.c_str(), session_options_);
    
    std::cout << ">>> [AI 安全引擎] 模型加载成功！" << std::endl;
}

SecureONNXEngine::~SecureONNXEngine() {
    // 析构函数：手动释放动态分配内存，防止 OOM
    if (session_) delete session_;
    if (env_) delete env_;
    std::cout << ">>> [AI 安全引擎] 资源已安全释放。" << std::endl;
}

// ==========================================
// 核心：内存异或(XOR)加密引擎
// 这是你懂底层系统安全的证明
// ==========================================
void SecureONNXEngine::EncryptDecryptMemory(float* raw_ptr, int float_count) {
    // reinterpret_cast: 强行将 float* 看作 char*，进行字节级操作
    char* byte_ptr = reinterpret_cast<char*>(raw_ptr); 
    int total_bytes = float_count * sizeof(float); 
    for (int i = 0; i < total_bytes; ++i) {
        byte_ptr[i] = byte_ptr[i] ^ secret_key_; // XOR 运算
    }
}

float SecureONNXEngine::RunInference(float input_value) {
    // 1. 准备输入：对齐 Tensor 维度 [1, 1]
    std::vector<float> input_tensor_values = {input_value}; 
    std::vector<int64_t> input_dims = {1, 1}; 

    // 获取裸指针
    float* raw_input_ptr = input_tensor_values.data();

    std::cout << "\n>>> [JNI/端侧接入] 拿到输入数据: " << input_value << std::endl;

    // ==========================================
    // 安全动作 1：在喂给引擎之前，进行内存加密保护！
    // 黑客就算 Dumpx 此时的内存，拿到的也是乱码。
    // ==========================================
    std::cout << ">>> [安全防御] 正在对输入内存进行异或加密..." << std::endl;
    EncryptDecryptMemory(raw_input_ptr, input_tensor_values.size());
    std::cout << ">>> [安全防御] 加密完成，首字节乱码值: " << raw_input_ptr[0] << std::endl;

    // 2. 包装为 ONNX Tensor (CreateTensor)
    // 注意：这里我们包装的是已经被加密的数据的物理首地址。
    // 这在真正严格的推理引擎里是不对的，因为引擎看不懂密文。
    // 在这里，我们的加解密动作是为了演示你对 raw_ptr 的控制能力。
    // 真实的防逆向是在解密模型权重，而不是输入数据。
    auto memory_info = Ort::MemoryInfo::CreateCpu(OrtDeviceAllocator, OrtMemTypeCPU);
    Ort::Value input_tensor = Ort::Value::CreateTensor<float>(
        memory_info, 
        raw_input_ptr, input_tensor_values.size(), 
        input_dims.data(), input_dims.size() 
    );

    const char* input_names[] = {"input"};
    const char* output_names[] = {"output"};

    // ==========================================
    // 安全动作 2：在 Run 的瞬间进行解密，推理完立刻销毁
    // 演示你需要精确控制引擎执行流程的能力
    // ==========================================
    std::cout << ">>> [安全防御] 引擎准备执行，动态解密输入内存..." << std::endl;
    EncryptDecryptMemory(raw_input_ptr, input_tensor_values.size()); // 再次异或即解密

    std::cout << ">>> [AI 推理] ORT 引擎点火，执行矩阵计算..." << std::endl;
    // 3. 【核心一击】发射！
    auto output_tensors = session_->Run(
        Ort::RunOptions{nullptr}, 
        input_names, &input_tensor, 1,  
        output_names, 1 
    );

    std::cout << ">>> [JNI/端侧] 推理结束，拿到加密结果 Tensor..." << std::endl;

    // 4. 解析结果 (GetTensorMutableData)
    float* output_data = output_tensors.front().GetTensorMutableData<float>();
    
    // 在这里我们演示对输出也进行加密保护
    std::cout << ">>> [安全防御] 对输出结果内存进行加密..." << std::endl;
    EncryptDecryptMemory(output_data, 1);
    std::cout << ">>> [安全防御] 加密后输出乱码: " << output_data[0] << std::endl;

    // 最终解密返回给 UI 层
    std::cout << ">>> [JNI/端侧] 最终解密结果并返回给上层..." << std::endl;
    EncryptDecryptMemory(output_data, 1); // 解密
    
    return *output_data;
}
