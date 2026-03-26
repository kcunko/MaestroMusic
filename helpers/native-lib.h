#pragma once

#include <android_native_app_glue.h>
#include <string>
#include <vector>

#include "FileLoader.h"

#define LOG_TAG "MaestroRLTemplateJNI"
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, LOG_TAG, __VA_ARGS__)

typedef enum return_type {
    BOOLEAN = 0,
    INT     = 1,
    VOID    = 2,
    FILEINFO = 3
} return_type;

template<typename T> struct JniTypeSignature;
template<> struct JniTypeSignature<int> { static constexpr const char* value = "I"; };
template<> struct JniTypeSignature<bool> { static constexpr const char* value = "Z"; };
template<> struct JniTypeSignature<jstring> { static constexpr const char* value = "Ljava/lang/String;"; };
template<> struct JniTypeSignature<const char*> { static constexpr const char* value = "Ljava/lang/String;"; };

extern "C" struct android_app *GetAndroidApp(void); // from RayLib

class scopedJniEnv {

public:
    scopedJniEnv(ANativeActivity* activity) : activity(activity)
    {
        if (activity->vm->AttachCurrentThread(&env, nullptr) != JNI_OK) {
            env = nullptr;
        }
    }
    ~scopedJniEnv()
    {
        if (env == nullptr) return;
        for (auto & o : obj_list ) env->DeleteLocalRef(o);
        //for (auto & m : method_list ) env->DeleteLocalRef(m);
        for (auto & s : string_list ) env->DeleteLocalRef(s);
        for (auto & c : class_list ) env->DeleteLocalRef(c);
        //for (auto & f : field_list ) env->DeleteLocalRef(f);

        activity->vm->DetachCurrentThread();
    }

    bool initFailed() {
        return (env == nullptr);
    }

    JNIEnv* getEnv() {
        return env;
    }

    bool checkException() {
        if (env == nullptr) return false;
        if (env->ExceptionCheck()) {
            env->ExceptionDescribe();
            env->ExceptionClear();
            return true;
        }
        return false;
    }

    jstring NewStringUTF(const std::string& str) {
        if (env == nullptr) return nullptr;
        jstring s = env->NewStringUTF(str.c_str());
        string_list.emplace_back(s);
        return s;
    }

    jstring GetObjectField(jobject obj, jfieldID fieldId) {
        if (env == nullptr) return nullptr;
        jstring s = (jstring) env->GetObjectField(obj, fieldId);
        string_list.emplace_back(s);
        return s;
    }

    jclass GetObjectClass(jobject obj) {
        if (env == nullptr) return nullptr;
        jclass c = env->GetObjectClass(obj);
        if (c != nullptr) class_list.emplace_back(c);
        return c;
    }

    jclass FindClass(const std::string& name) {
        if (env == nullptr) return nullptr;
        jclass c = env->FindClass(name.c_str());
        if (c != nullptr) class_list.emplace_back(c);
        return c;
    }

    jmethodID GetMethodID(jclass clazz, const std::string& name, const std::string& signature) {
        if (env == nullptr) return nullptr;
        jmethodID jm = env->GetMethodID(clazz, name.c_str(), signature.c_str());
        //if (jm != nullptr) method_list.emplace_back(jm);
        return jm;
    }

    jobject NewObject(jclass clazz, jmethodID methodID, jobject aclass, jclass taclass) {
        if (env == nullptr) return nullptr;
        jobject o = env->NewObject(clazz, methodID, aclass, taclass);
        if (o != nullptr) obj_list.emplace_back(o);
        return o;
    }

    jobject CallObjectMethod(jobject obj, jmethodID methodID, ...) {
        if (env == nullptr) return nullptr;
        jobject o = env->CallObjectMethod(obj, methodID);
        if (o != nullptr) obj_list.emplace_back(o);
        return o;
    }

    jfieldID GetFieldID(jclass clazz, const std::string& name, const std::string& signature) {
        if (env == nullptr) return nullptr;
        jfieldID jf = env->GetFieldID(clazz, name.c_str(), signature.c_str());
        //if (jf != nullptr) field_list.emplace_back(jf);
        return jf;
    }


protected:
    JNIEnv* env = nullptr;
    ANativeActivity* activity;
    std::vector<jclass> class_list;
    std::vector<jstring> string_list;
    //std::vector<jmethodID> method_list;
    std::vector<jobject> obj_list;
    //std::vector<jfieldID> field_list;
};


void openActivity(ANativeActivity* activity, char classNm[]);

//bool callNativeActivityMethod(ANativeActivity* activity, const std::string& method_name, const std::string& path = "");
//bool callNativeActivityBoolMethod(ANativeActivity* activity, const std::string& method_name = "")
//jobject callNativeActivityObjectMethod(ANativeActivity* activity, const std::string& method_name, int iparam);
std::string get_string_field_from_java_object(scopedJniEnv& sje, jobject obj, const char* fieldName);
long get_long_field_from_java_object(scopedJniEnv& sje, jobject obj, const char* fieldName);

// Helper function to convert C++ strings to jstrings.
// It leaves other types unchanged.
template<typename T>
T convert_arg(JNIEnv* env, T arg) {
    if constexpr (std::is_same_v<T, const char*> || std::is_same_v<T, std::string>) {
        // This branch is only compiled if the type T is a string type.
        const char* c_str = nullptr;
        if constexpr (std::is_same_v<T, std::string>) {
            c_str = arg.c_str();
        } else {
            c_str = arg;
        }
        return (T)env->NewStringUTF(c_str); // Cast back to T to satisfy the template
    } else {
        // For all other types (int, bool, jobject, etc.), do nothing.
        return arg;
    }
}

/*
// Helper to clean up jstrings we created.
void cleanup_jstrings(JNIEnv* env, ...) {
    // This is a placeholder for a more advanced implementation if needed.
    // The current design cleans up immediately after the call.
}
*/

template<typename... Args>
bool callNativeActivityMethod(return_type r, void *pReturnValue, ANativeActivity* activity, const std::string& method_name,  Args... args) {
    scopedJniEnv sje(activity);
    if (sje.initFailed()) return false; // Failed to get JNI environment

    jclass mainActivityClass = sje.GetObjectClass(activity->clazz);
    if (mainActivityClass == nullptr) {
        return 0; // Failed to find the class
    }

    std::string signature = "(";
    (signature += ... += JniTypeSignature<Args>::value);
    signature += ")";

    bool success = true;

    switch (r) {
        case return_type::VOID:
            signature += "V";
            break;
        case return_type::BOOLEAN:
            signature += "Z";
            break;
        case return_type::INT:
            signature += "I";
            break;
        case return_type::FILEINFO:
            signature += "Lcom/maestro/rltemplate/FLFileInfo;";
            //signature += "Ljava/lang/Object;"; // Assuming the method returns some Object
            break;
    }

    jmethodID methodId = sje.GetMethodID(mainActivityClass, method_name.c_str(), signature.c_str());
    if (methodId == nullptr) {
        success = false;
    }

    if (success) {
        if (r == return_type::VOID) {
            sje.getEnv()->CallVoidMethod(activity->clazz, methodId, convert_arg(sje.getEnv(), args)...);
        } else if (r == return_type::BOOLEAN) {
            bool *pRes = (bool *) pReturnValue;
            *pRes = sje.getEnv()->CallBooleanMethod(activity->clazz, methodId, convert_arg(sje.getEnv(), args)...);
        } else if (r == return_type::INT) {
            int *pRes = (int *) pReturnValue;
            *pRes = sje.getEnv()->CallIntMethod(activity->clazz, methodId, convert_arg(sje.getEnv(), args)...);
        } else if (r == return_type::FILEINFO) {
            std::shared_ptr<FLFileInfo> *pFileInfoPtr = (std::shared_ptr<FLFileInfo> *) pReturnValue;
            jobject obj = sje.getEnv()->CallObjectMethod(activity->clazz, methodId, convert_arg(sje.getEnv(), args)...);
            if (obj != nullptr) {
                std::string name = get_string_field_from_java_object(sje, obj, "name");
                std::string gdid = get_string_field_from_java_object(sje, obj, "gdid");
                long size = get_long_field_from_java_object(sje, obj, "size");
                std::string mime = get_string_field_from_java_object(sje, obj, "mimeType");
                (*pFileInfoPtr).reset(new FLFileInfo(name, gdid, size, mime));
            } else {
                (*pFileInfoPtr).reset();
            }
        } else {
            success = false;
        }
        sje.checkException();
    }

    return success;
}

template<typename... Args>
void callVoidNativeActivityMethod(ANativeActivity* activity, const std::string& method_name, Args... args) {
    callNativeActivityMethod(return_type::VOID, NULL, activity, method_name, args...);
}

template<typename... Args>
int callIntNativeActivityMethod(ANativeActivity* activity, const std::string& method_name, Args... args) {
    int res = 0;
    if (callNativeActivityMethod(return_type::INT, &res, activity, method_name, args...)) {
        return res;
    }
    return 0;
}

template<typename... Args>
bool callBoolNativeActivityMethod(ANativeActivity* activity, const std::string& method_name, Args... args) {
    bool res = false;
    if (callNativeActivityMethod(return_type::BOOLEAN, &res, activity, method_name, args...)) {
        return res;
    }
    return false;
}

template<typename... Args>
bool callFileInfoNativeActivityMethod(ANativeActivity* activity, const std::string& method_name, std::shared_ptr<FLFileInfo> &fileInfoPtr, Args... args) {
    if (callNativeActivityMethod(return_type::FILEINFO, &fileInfoPtr, activity, method_name, args...)) {
        return true;
    }
    return false;
}