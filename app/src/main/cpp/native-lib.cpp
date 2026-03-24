#include <jni.h>
#include <string>
#include <android/log.h> // Android 专用的打印日志库
#include "secure_onnx_engine.h"

// 定义一个能在 Android Logcat 里搜到的专属标签
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, "AI_ENGINE_TAG", __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, "AI_ENGINE_TAG", __VA_ARGS__)

extern "C" JNIEXPORT jstring JNICALL
Java_com_example_secureaiengine_MainActivity_stringFromJNI(
        JNIEnv* env,
        jobject /* this */) {

    // 极其硬核的路径：咱们一会用 adb 命令，强行把模型塞到手机的这个极客目录里
    std::string model_path = "/data/local/tmp/simple_model.onnx";
    
    // 咱们之前测试的数字 8.0，预期结果是 3 * 8 + 10 = 34.0
    float test_value = 8.0f; 
    float result = -1.0f;

    try {
        LOGI(">>> 正在初始化底层安全引擎...");
        // 实例化咱们写的引擎！
        SecureONNXEngine engine(model_path);

        LOGI(">>> 引擎加载成功，准备推理输入值: %f", test_value);
        // 执行推理！
        result = engine.RunInference(test_value);

        LOGI(">>> 底层推理完美结束，结果: %f", result);
        
    } catch (const std::exception& e) {
        LOGE(">>> [致命错误] 引擎崩溃: %s", e.what());
        return env->NewStringUTF("C++ 引擎崩溃了，去查 Logcat！");
    }

    // 把算出来的结果拼接成一句话，传回给 Android UI 界面
    std::string final_msg = "C++底层安全推理结果: y = " + std::to_string(result);
    return env->NewStringUTF(final_msg.c_str());
}
