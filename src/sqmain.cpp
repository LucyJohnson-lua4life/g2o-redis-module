#include <sqapi.h>
#include <iostream>
using namespace std;
#include <RedisClient.h>


/* squirreldoc (func)
*
* This is an entry point for the module.
*
* @version	0.1
* @side		shared
* @name		sqmodule_load
* @param	(HSQUIRRELVM) vm the squirrel vm.
* @param	(HSQAPI) api the api ptr containing all of the squirrel functions.
* @return	(int) returns a function status.
*
*/
extern "C" SQRESULT SQRAT_API sqmodule_load(HSQUIRRELVM vm, HSQAPI api)
{
	SqModule::Initialize(vm, api);

	Sqrat::RootTable rootTable(vm);

	rootTable.Bind("RedisClient", Sqrat::Class<RedisClient, Sqrat::NoCopy<RedisClient>>(vm, "RedisClient")
		.Ctor<>()
		.Func("set", &RedisClient::set)
		.Func("get", &RedisClient::get)
	);		

	return SQ_OK;
}

/* squirreldoc (func)
*
* This is an exit point for the module.
*
* @version	0.1
* @side		shared
* @name		sqmodule_unload
* @param	(HSQUIRRELVM) vm the squirrel vm.
* @param	(HSQAPI) api the api ptr containing all of the squirrel functions.
* @return	(int) returns a function status (return SQ_OK to tell squirrel that shared lib can be unloaded from memory).
*
*/
extern "C" SQRESULT SQRAT_API sqmodule_unload(HSQUIRRELVM vm, HSQAPI api)
{
	return SQ_OK;
}