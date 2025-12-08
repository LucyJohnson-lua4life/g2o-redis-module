#include <sqapi.h>
#include "RedisClient.h"

using namespace std;

Sqrat::Table hgetalll(HSQUIRRELVM vm) {
    Sqrat::Table t(vm);
    // fill table...
    return nullptr;
}

extern "C" SQRESULT SQRAT_API sqmodule_load(HSQUIRRELVM vm, HSQAPI api) {
    SqModule::Initialize(vm, api);
    Sqrat::DefaultVM::Set(vm);

    Sqrat::RootTable root(vm);

    // Bind RedisClient
    Sqrat::Class<RedisClient, Sqrat::NoCopy<RedisClient>> cls(vm, "RedisClient");

    // Constructors
    cls.Ctor<>();
    cls.Ctor<const std::string&, int>();

    // String commands
    cls.Func("set", &RedisClient::set);
    cls.Func("get", &RedisClient::get);

    // Hash commands
    cls.Func("hset", &RedisClient::hset);
    cls.Func("hget", &RedisClient::hget);
    cls.Func("hincrby", &RedisClient::hincrby);
    cls.SquirrelFunc("hgetallFlat", hgetallFlat);
 
    // NEW Sqrat/Squirrel table version
    

    // Key commands
    cls.Func("exists", &RedisClient::exists);
    cls.Func("del", &RedisClient::del);
    cls.Func("hdel", &RedisClient::hdel);

    // Register class
    root.Bind("RedisClient", cls);

    return SQ_OK;
}

extern "C" SQRESULT SQRAT_API sqmodule_unload(HSQUIRRELVM vm, HSQAPI api) {
    return SQ_OK;
}