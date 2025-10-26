//
// sqratPureFunction: Squirrel Function Wrapper without env
//

//
// Copyright (c) 2009 Brandon Jones
// Copyirght 2011 Li-Cheng (Andy) Tai
//
// This software is provided 'as-is', without any express or implied
// warranty. In no event will the authors be held liable for any damages
// arising from the use of this software.
//
// Permission is granted to anyone to use this software for any purpose,
// including commercial applications, and to alter it and redistribute it
// freely, subject to the following restrictions:
//
//  1. The origin of this software must not be misrepresented; you must not
//  claim that you wrote the original software. If you use this software
//  in a product, an acknowledgment in the product documentation would be
//  appreciated but is not required.
//
//  2. Altered source versions must be plainly marked as such, and must not be
//  misrepresented as being the original software.
//
//  3. This notice may not be removed or altered from any source
//  distribution.
//

#if !defined(_SCRAT_SQPUREFUNCTION_H_)
#define _SCRAT_SQPUREFUNCTION_H_

#include <squirrel.h>
#include "sqratObject.h"

namespace Sqrat {

    /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
    /// Represents a function (without strong ref to env) in Squirrel
    /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
    class PureFunction {

        friend class TableBase;
        friend class Table;
        friend class ArrayBase;
        friend struct Var<PureFunction>;

    private:

        HSQUIRRELVM vm = nullptr;
        HSQOBJECT obj;

    public:
        /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
        /// Default constructor (null)
        ///
        /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
        PureFunction() {
            sq_resetobject(&obj);
        }

        /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
        /// Copy constructor
        ///
        /// \param sf PureFunction to copy
        ///
        /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
        PureFunction(const PureFunction& sf) : vm(sf.vm), obj(sf.obj) {
            sq_addref(vm, &obj);
        }

        /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
       /// Move constructor
       ///
       /// \param sf PureFunction to move
       ///
       /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
        PureFunction(PureFunction&& sf) noexcept : vm(sf.vm), obj(sf.obj) {
            sf.vm = nullptr;
            sq_resetobject(&sf.obj);
        }

        /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
        /// Constructs a PureFunction from a slot in an Object
        ///
        /// \param e    Object that potentially contains a Squirrel function in a slot
        /// \param slot Name of the slot to look for the Squirrel function in
        ///
        /// \remarks
        /// This function MUST have its Error handled if it occurred.
        ///
        /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
        PureFunction(const Object& e, const SQChar* slot) : vm(e.GetVM()) {
            Object so = e.GetSlot(slot);
            obj = so.GetObject();
            sq_addref(vm, &obj);
#if !defined (SCRAT_NO_ERROR_CHECKING)
            SQObjectType value_type = so.GetType();
            if (value_type != OT_CLOSURE && value_type != OT_NATIVECLOSURE && value_type != OT_CLASS) {
                // Note that classes can also be considered functions in Squirrel
                SQTHROW(vm, _SC("function not found in slot"));
            }
#endif
        }

        /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
        /// Constructs a PureFunction from the Squirrel function object
        ///
        /// \param v VM that the function will exist in
        /// \param o Squirrel object that should already represent a Squirrel function
        ///
        /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
        PureFunction(HSQUIRRELVM v, HSQOBJECT o) : vm(v), obj(o) {
            sq_addref(vm, &obj);
        }

        /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
        /// Destructor
        ///
        /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
        ~PureFunction() {
            Release();
        }

        /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
        /// Assignment copy operator
        ///
        /// \param sf PureFunction to copy
        ///
        /// \return The PureFunction itself
        ///
        /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
        PureFunction& operator=(const PureFunction& sf) {
            if (this == &sf)
                return *this;

            Release();
            vm = sf.vm;
            obj = sf.obj;
            sq_addref(vm, &obj);
            return *this;
        }

        /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
        /// Assignment move operator
        ///
        /// \param sf PureFunction to move
        ///
        /// \return The PureFunction itself
        ///
        /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
        PureFunction& operator=(PureFunction&& sf) noexcept {
            Release();
            vm = sf.vm;
            obj = sf.obj;

            sf.vm = nullptr;
            sq_resetobject(&sf.obj);
            return *this;
        }

        /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
        /// Checks whether the PureFunction is null
        ///
        /// \return True if the PureFunction currently has a null value, otherwise false
        ///
        /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
        bool IsNull() const {
            return sq_isnull(obj);
        }

        /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
        /// Gets the Squirrel function object for this PureFunction (copy)
        ///
        /// \return Squirrel object representing the PureFunction
        ///
        /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
        HSQOBJECT GetFunc() const {
            return obj;
        }

        /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
        /// Gets the Squirrel function object for this PureFunction (reference)
        ///
        /// \return Squirrel object representing the PureFunction
        ///
        /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
        HSQOBJECT& GetFunc() {
            return obj;
        }

        /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
        /// Gets the Squirrel VM for this PureFunction (copy)
        ///
        /// \return Squirrel VM associated with the PureFunction
        ///
        /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
        HSQUIRRELVM GetVM() const {
            return vm;
        }

        /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
        /// Gets the Squirrel VM for this PureFunction (reference)
        ///
        /// \return Squirrel VM associated with the PureFunction
        ///
        /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
        HSQUIRRELVM& GetVM() {
            return vm;
        }

        /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
        /// Sets the PureFunction to null (removing its references to underlying Squirrel objects)
        ///
        /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
        void Release() {
            if (!IsNull()) {
                sq_release(vm, &obj);
                sq_resetobject(&obj);
            }
        }

        /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
        /// Runs the PureFunction with given env and returns its value as a SharedPtr
        ///
        /// \param env Squirrel object that should represent the environment of the function
        /// 
        /// \tparam R Type of return value (fails if return value is not of this type)
        /// \tparam Args... Variadic template arguments of the PureFunction (usually doesnt need to be defined explicitly)
        ///
        /// \return SharedPtr containing the return value (or null if failed)
        ///
        /// \remarks
        /// This function MUST have its Error handled if it occurred.
        ///
        /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
        template <class R, class... Args>
        SharedPtr<R> EvaluateEnv(HSQOBJECT env, Args... args) {
            SQInteger top = sq_gettop(vm);

            sq_pushobject(vm, obj);
            sq_pushobject(vm, env);

#if !defined (SCRAT_NO_ERROR_CHECKING)
            SQInteger nparams;
            SQInteger nfreevars;

            if (obj._type != OT_NATIVECLOSURE &&
                SQ_SUCCEEDED(sq_getclosureinfo(vm, -2, &nparams, &nfreevars)) && (nparams != sizeof...(Args) + 1)) {
                sq_pop(vm, 2);
                SQTHROW(vm, _SC("wrong number of parameters"));
                return SharedPtr<R>();
            }
#endif

            (PushVar(vm, args), ...);

#if !defined (SCRAT_NO_ERROR_CHECKING)
            SQRESULT result = sq_call(vm, sizeof...(Args) + 1, true, ErrorHandling::IsEnabled());

            //handle an error: pop the stack and throw the exception
            if (SQ_FAILED(result)) {
                sq_settop(vm, top);
                SQTHROW(vm, LastErrorString(vm));
                return SharedPtr<R>();
            }
#else
            sq_call(vm, 2, true, ErrorHandling::IsEnabled());
#endif

            SharedPtr<R> ret = Var<SharedPtr<R> >(vm, -1).value;
            sq_settop(vm, top);
            return ret;
        }

        /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
        /// Runs the PureFunction with context from squirrel stack and returns its value as a SharedPtr
        ///
        /// \tparam Args... Variadic template arguments of the PureFunction (usually doesnt need to be defined explicitly)
        /// \tparam R Type of return value (fails if return value is not of this type)
        ///
        /// \return SharedPtr containing the return value (or null if failed)
        ///
        /// \remarks
        /// This function MUST have its Error handled if it occurred.
        ///
        /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
        template <class R, class... Args>
        SharedPtr<R> Evaluate(Args... args) {
            HSQOBJECT env;
            sq_getstackobj(vm, 1, &env);
            
            return EvaluateEnv(env, args...);
        }

        /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
        /// Runs the PureFunction with given env
        ///
        /// \param env Squirrel object that should represent the environment of the function
        ///
        /// \tparam Args... Variadic template arguments of the PureFunction (usually doesnt need to be defined explicitly)
        ///
        /// \remarks
        /// This function MUST have its Error handled if it occurred.
        ///
        /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
        template <class... Args>
        void ExecuteEnv(HSQOBJECT env, Args... args) {
            SQInteger top = sq_gettop(vm);

            sq_pushobject(vm, obj);
            sq_pushobject(vm, env);

#if !defined (SCRAT_NO_ERROR_CHECKING)
            SQInteger nparams;
            SQInteger nfreevars;
            if (obj._type != OT_NATIVECLOSURE &&
                SQ_SUCCEEDED(sq_getclosureinfo(vm, -2, &nparams, &nfreevars)) && (nparams != sizeof...(Args) + 1)) {
                sq_pop(vm, 2);
                SQTHROW(vm, _SC("wrong number of parameters"));
                return;
            }
#endif

            (PushVar(vm, args), ...);

#if !defined (SCRAT_NO_ERROR_CHECKING)
            SQRESULT result = sq_call(vm, sizeof...(Args) + 1, false, ErrorHandling::IsEnabled());
            sq_settop(vm, top);

            //handle an error: throw the exception
            if (SQ_FAILED(result)) {
                SQTHROW(vm, LastErrorString(vm));
                return;
            }
#else
            sq_call(vm, 2, false, ErrorHandling::IsEnabled());
            sq_settop(vm, top);
#endif
        }

        /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
        /// Runs the PureFunction with context from squirrel stack
        ///
        /// \tparam Args... Variadic template arguments of the PureFunction (usually doesnt need to be defined explicitly)
        ///
        /// \remarks
        /// This function MUST have its Error handled if it occurred.
        ///
        /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
        template <class... Args>
        void Execute(Args... args) {
            HSQOBJECT env;
            sq_getstackobj(vm, 1, &env);

            ExecuteEnv(env, args...);
        }

        /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
        /// Runs the PureFunction
        ///
        /// \tparam Args... Variadic template arguments of the PureFunction (usually doesnt need to be defined explicitly)
        ///
        /// \remarks
        /// This function MUST have its Error handled if it occurred.
        ///
        /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
        template <class... Args>
        void operator()(Args... args) {
            Execute(args...);
        }
    };

    /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
    /// Used to get and push PureFunction instances to and from the stack as references (functions are always references in Squirrel)
    /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
    template<>
    struct Var<PureFunction> {

        PureFunction value; ///< The actual value of get operations

        /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
        /// Attempts to get the value off the stack at idx as a PureFunction
        ///
        /// \param vm  Target VM
        /// \param idx Index trying to be read
        ///
        /// \remarks
        /// Assumes the PureFunction environment is at index 1.
        ///
        /// \remarks
        /// This function MUST have its Error handled if it occurred.
        ///
        /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
        Var(HSQUIRRELVM vm, SQInteger idx) {
            HSQOBJECT sqValue;
            sq_getstackobj(vm, idx, &sqValue);
            value = PureFunction(vm, sqValue);
#if !defined (SCRAT_NO_ERROR_CHECKING)
            SQObjectType value_type = sq_gettype(vm, idx);
            if (value_type != OT_CLOSURE && value_type != OT_NATIVECLOSURE && value_type != OT_NULL) {
                SQTHROW(vm, FormatTypeError(vm, idx, _SC("closure")));
            }
#endif
        }

        /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
        /// Called by Sqrat::PushVar to put a PureFunction on the stack
        ///
        /// \param vm    Target VM
        /// \param value Value to push on to the VM's stack
        ///
        /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
        static void push(HSQUIRRELVM vm, const PureFunction& value) {
            sq_pushobject(vm, value.GetFunc());
        }
    };

    /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
    /// Used to get and push PureFunction instances to and from the stack as references (functions are always references in Squirrel)
    /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
    template<>
    struct Var<PureFunction&> : Var<PureFunction> { Var(HSQUIRRELVM vm, SQInteger idx) : Var<PureFunction>(vm, idx) {} };

    /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
    /// Used to get and push PureFunction instances to and from the stack as references (functions are always references in Squirrel)
    /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
    template<>
    struct Var<const PureFunction&> : Var<PureFunction> { Var(HSQUIRRELVM vm, SQInteger idx) : Var<PureFunction>(vm, idx) {} };

}

#endif
