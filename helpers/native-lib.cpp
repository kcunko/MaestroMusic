#include <jni.h>
#include <android/log.h> // For logging

#include "native-lib.h"

void openActivity(ANativeActivity* activity, char classNm[]) {
    scopedJniEnv sje(activity); if (sje.initFailed()) return;

    jstring className = sje.NewStringUTF(classNm);

    // 1. Get the class of the current NativeActivity (the context)
    jclass activityClass = sje.GetObjectClass(activity->clazz);
    if (activityClass == nullptr) {
        return;
    }

    jmethodID getClassLoaderMethod = sje.GetMethodID(activityClass, "getClassLoader", "()Ljava/lang/ClassLoader;");
    if (getClassLoaderMethod == nullptr) {
        return;
    }

    jobject classLoader = sje.CallObjectMethod(activity->clazz, getClassLoaderMethod);
    if (classLoader == nullptr) {
        return;
    }

    jclass classLoaderClass = sje.FindClass("java/lang/ClassLoader");
    if (classLoaderClass == nullptr) {
        return;
    }

    jmethodID findClassMethod = sje.GetMethodID(classLoaderClass, "loadClass", "(Ljava/lang/String;)Ljava/lang/Class;");
    if (findClassMethod == nullptr) {
        return;
    }

    // Create a C++ string to build the full class name
    std::string fullClassNameStr = "com.maestro.rltemplate.";
    fullClassNameStr += classNm;

    // Convert the C++ string to a jstring
    jstring targetClassNameJString = sje.NewStringUTF(fullClassNameStr.c_str());

    jclass targetActivityClass = (jclass)sje.CallObjectMethod(classLoader, findClassMethod, targetClassNameJString);

    if (targetActivityClass == nullptr) {
        //LOGE("ClassLoader could not find com.maestro.scores.SettingsActivity");
        // Use this to check for exceptions if the above fails
        sje.checkException();
        return;
    }

    jmethodID startActivityMethod = sje.GetMethodID(activityClass, "startActivity", "(Landroid/content/Intent;)V");

    jclass intentClass = sje.FindClass("android/content/Intent");
    jmethodID intentConstructor = sje.GetMethodID(intentClass, "<init>", "(Landroid/content/Context;Ljava/lang/Class;)V");

    jobject intentObject = sje.NewObject(intentClass, intentConstructor, activity->clazz, targetActivityClass);

    sje.getEnv()->CallVoidMethod(activity->clazz, startActivityMethod, intentObject);
}

std::string get_string_field_from_java_object(scopedJniEnv& sje, jobject obj, const char* fieldName) {

    std::string result_str = "";
    jclass objClass = sje.GetObjectClass(obj);

    // Check if GetObjectClass failed (e.g., stale jobject)
    if (sje.checkException()) {
        return ""; // Return early
    }

    jfieldID fieldId = sje.GetFieldID(objClass, fieldName, "Ljava/lang/String;");
    if (sje.checkException() || !fieldId) {
        return ""; // Return early
    }

    jstring jstr_field = (jstring)sje.GetObjectField(obj, fieldId);
    if (sje.checkException()) {
    } else if (jstr_field) { // A null field is valid, so only proceed if it's not null
        const char* chars = sje.getEnv()->GetStringUTFChars(jstr_field, nullptr);
        if (chars) {
            result_str = chars;
            sje.getEnv()->ReleaseStringUTFChars(jstr_field, chars);
        }
    }

    return result_str;
}

long get_long_field_from_java_object(scopedJniEnv& sje, jobject obj, const char* fieldName)
{
    std::string result_str = "";
    jclass objClass = sje.GetObjectClass(obj);

    // Check if GetObjectClass failed (e.g., stale jobject)
    if (sje.checkException()) {
        return 0; // Return early
    }

    jfieldID fieldId = sje.GetFieldID(objClass, fieldName, "J");
    if (sje.checkException() || !fieldId) return 0;

    jlong val = sje.getEnv()->GetLongField(obj, fieldId);
    return val;
}

// **************************************************************************************************

void openSettingsActivity(ANativeActivity* activity) {
    openActivity(activity, "SettingsActivity");
}
