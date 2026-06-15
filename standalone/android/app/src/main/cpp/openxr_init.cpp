// OpenXR loader initialization for Android
// This must be called early from Java before SDL or any other native code initializes

#include <jni.h>
#include <android/log.h>

#define XR_USE_PLATFORM_ANDROID
#include <openxr/openxr.h>
#include <openxr/openxr_platform.h>

#define LOG_TAG "OpenXR-Init"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, LOG_TAG, __VA_ARGS__)

extern "C" JNIEXPORT jboolean JNICALL
Java_org_vpinball_app_VPinballActivity_initializeOpenXRLoader(JNIEnv* env, jobject activity)
{
    LOGI("Initializing OpenXR loader for Android...");

    // Create the XrLoaderInitInfoAndroidKHR structure
    XrLoaderInitInfoAndroidKHR loaderInitInfo = { XR_TYPE_LOADER_INIT_INFO_ANDROID_KHR };
    loaderInitInfo.applicationVM = nullptr;
    loaderInitInfo.applicationContext = nullptr;

    // Get the JavaVM
    JavaVM* vm = nullptr;
    if (env->GetJavaVM(&vm) != JNI_OK) {
        LOGE("Failed to get JavaVM");
        return JNI_FALSE;
    }
    loaderInitInfo.applicationVM = vm;

    // Convert the local reference to a global reference for the Activity
    jobject globalActivity = env->NewGlobalRef(activity);
    if (globalActivity == nullptr) {
        LOGE("Failed to create global reference to Activity");
        return JNI_FALSE;
    }
    loaderInitInfo.applicationContext = globalActivity;

    // Initialize the OpenXR loader
    PFN_xrInitializeLoaderKHR xrInitializeLoaderKHR = nullptr;
    XrResult result = xrGetInstanceProcAddr(XR_NULL_HANDLE, "xrInitializeLoaderKHR",
                                            (PFN_xrVoidFunction*)&xrInitializeLoaderKHR);

    if (XR_FAILED(result) || xrInitializeLoaderKHR == nullptr) {
        LOGE("Failed to get xrInitializeLoaderKHR function pointer: %d", result);
        env->DeleteGlobalRef(globalActivity);
        return JNI_FALSE;
    }

    result = xrInitializeLoaderKHR((XrLoaderInitInfoBaseHeaderKHR*)&loaderInitInfo);
    if (XR_FAILED(result)) {
        LOGE("xrInitializeLoaderKHR failed: %d", result);
        env->DeleteGlobalRef(globalActivity);
        return JNI_FALSE;
    }

    LOGI("OpenXR loader initialized successfully");
    // Keep the global ref alive - the loader needs it throughout the app lifetime
    return JNI_TRUE;
}
