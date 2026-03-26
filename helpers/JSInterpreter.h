//
// Created by kcunko on 27.11.2019..
//

#ifndef DFMESTIMATOR_CSPIDERMONKEY_H
#define DFMESTIMATOR_CSPIDERMONKEY_H

//https://stackoverflow.com/questions/76259270/registering-callback-functions-in-embedded-quickjs-project

#define JS_THREADSAFE 1

#include <string>
#include <memory>
#include <helpers.h>
#include <boost/thread/mutex.hpp>
#include <thread>
#include <vector>

#include "quickjs/quickjs.h"

#define JS_INIT_MODULE js_init_module_klib

JSModuleDef *JS_INIT_MODULE(JSContext*, const char*);

typedef struct {
    int risk = -1;
    int hist = 0;
    std::string error;
} interpreter_result;

typedef struct {
    void *pData = NULL;
    std::vector<std::pair<int, std::string>> trx_change_data;
    interpreter_result result;
} interpreter_data;

class JSInterpreter {

public:

    JSInterpreter();

    void Reset();

    void Stop();

    ~JSInterpreter();

    bool Eval(const std::string &script, interpreter_data *pData);

protected:

    JSRuntime* runtime = NULL;
    JSContext* ctx = NULL;

    JSMallocFunctions malloc_hooks;
    JSMemoryUsage stats;

};

typedef std::shared_ptr<JSInterpreter> CJSInterpreterPtr;

//#define spidermonkey CSpiderMonkey::instance()

#endif //DFMESTIMATOR_CSPIDERMONKEY_H
