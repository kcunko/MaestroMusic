//
// Created by kcunko on 27.11.2019..
//

#include "JSInterpreter.h"
#include "helpers.h"

#include "globalstat.h"

#include <malloc.h>

// https://stackoverflow.com/questions/75045412/in-quickjs-what-is-proper-way-to-capture-a-string-in-a-struct
// https://github.com/Kozova1/quickjs-example/blob/master/main.c
// https://stackoverflow.com/questions/76259270/registering-callback-functions-in-embedded-quickjs-project

void* sks_trace_malloc(JSMallocState *state, size_t size) {
    return malloc(size);
}

void sks_trace_free(JSMallocState *state, void* ptr) {
    free(ptr);
}

void* sks_trace_realloc(JSMallocState *state, void* ptr, size_t size) {
    if (!ptr) return malloc(size);
    if (!size) {
        free(ptr);
        return NULL;
    }
    return realloc(ptr, size);
}

static JSValue js_print_to_log(JSContext* ctx, JSValueConst this_val, int argc, JSValueConst* argv) {
    int i;
    const char* str;
    size_t len;

    std::string res;

    for (i = 0; i < argc; i++) {
        if (i != 0) fputc(' ', stdout);
        str = JS_ToCStringLen(ctx, &len, argv[i]);
        if (!str) return JS_EXCEPTION;
        res += str;
        JS_FreeCString(ctx, str);
    }

    if (res.length()) BOOST_LOG_TRIVIAL(info) << "[ELOG] "<< res;

    return JS_UNDEFINED;
}

void init_c_hooks(JSContext* ctx) {
    JSValue global_obj = JS_GetGlobalObject(ctx);

    JS_SetPropertyStr(ctx, global_obj, "log",
                      JS_NewCFunction(ctx, js_print_to_log, "log", 1));

    JS_FreeValue(ctx, global_obj);
}

void dump_value_to_stream(JSContext* ctx, FILE* stream, JSValueConst val) {
    const char* strval = JS_ToCString(ctx, val);
    if (strval) {
        fprintf(stderr, "%s\n", strval);
        JS_FreeCString(ctx, strval);
    } else {
        fprintf(stderr, "[exception]\n");
    }
}

JSInterpreter::JSInterpreter()
{
    malloc_hooks.js_malloc = sks_trace_malloc;
    malloc_hooks.js_free = sks_trace_free;
    malloc_hooks.js_realloc = sks_trace_realloc;
    malloc_hooks.js_malloc_usable_size =  (size_t (*)(const void *))malloc_usable_size;
    runtime = JS_NewRuntime2(&malloc_hooks, NULL);
    if (!runtime) {
        ssout << "No JS runtime!";
        return;
    }
    ctx = JS_NewContext(runtime);

    if (!ctx) {
        ssout << "Failed to create a new JS context";
        return;
    }

    init_c_hooks(ctx);

    JSValue global_obj = JS_GetGlobalObject(ctx);
    JS_SetPropertyStr(ctx, global_obj, "print_to_log", JS_NewCFunction(ctx, js_print_to_log, "print_to_log", 0));
    JS_FreeValue(ctx, global_obj);
}

JSInterpreter::~JSInterpreter()
{
    if (ctx) {
        JS_FreeContext(ctx);
    }

    if (runtime) {
        JS_FreeRuntime(runtime);
    }
}

void JSInterpreter::Reset()
{
}

bool JSInterpreter::Eval(const std::string &script, interpreter_data *pData)
{
    if (!runtime) {
        ssout << "No JS runtime!";
        return false;
    }

    if (!ctx) {
        ssout << "No JS context";
        return false;
    }

    if (pData) {
        JSValue global_obj = JS_GetGlobalObject(ctx);
        int64_t address = reinterpret_cast<int64_t>(pData);
        JS_SetPropertyStr(ctx, global_obj, "__ptr__", JS_NewInt64(ctx, address));
    }

    bool rres = true;
    JSValue eres = JS_Eval(ctx, script.c_str(), script.length(), "<input>", 0);
    if (JS_IsException(eres)) {
        JSValue exception = JS_GetException(ctx);
        auto s = JS_ToCString(ctx, exception);
        pData->result.error = s?s:"";
        /*
        JS_BOOL is_error = JS_IsError(ctx, exception);
        dump_value_to_stream(ctx, stderr, exception);
        if (s) JS_FreeCString(ctx, s);
        if (is_error) {
            JSValue stack = JS_GetPropertyStr(ctx, exception, "stack");
            if (!JS_IsUndefined(stack)) {
                dump_value_to_stream(ctx, stderr, stack);
            }
            JS_FreeValue(ctx, stack);
        }
        */
        JS_FreeCString(ctx, s);
        JS_FreeValue(ctx, exception);
        rres = false;
    } /*else {
        int res;
        if (JS_ToInt32(ctx,&res,eres)<0) {
            auto s = JS_ToCString(ctx, JS_GetException(ctx));
            std::string error = s?s:"";
            if (s) JS_FreeCString(ctx, s);
            pData->result.errormsg = error;
        } else {
            pData->result.ires = res;
            rres = true;
        }
    }*/
    JS_FreeValue(ctx, eres);

    return rres;
}
