//------------------------------------------------------------------------------
/*

   Copyright © 2017-2026, Nigel Atkinson

License: The MIT License (http://www.opensource.org/licenses/mit-license.php)

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
*/

#ifndef LUA_BINDING_POD_H
#define LUA_BINDING_POD_H
#include <lua.hpp>
#include <type_traits>
#include "LuaBindingCommon.h"
#include "LuaException.h"

namespace ManualBind {

// Plain Old Data POD version.
// ---------------------------
// Use this for simpler classes/structures where coping is fairly cheap, and
// C++ and Lua *do not* need to operate on the *same instance*.
// I.e. push and fromStack create copies.
// Think of this as "by Value"
//
// B - the binding class / struct
// T - the class you are binding to Lua.

template <class B, class T>
struct PODBinding {
  static_assert(std::is_nothrow_copy_constructible_v<T>,
                "PODBinding requires T to be nothrow copy-constructible");

  static_assert(std::is_trivially_destructible_v<T>,
                "PODBinding requires T to be trivially destructible");

  // Push the object on to the Lua stack
  static void push(lua_State* L, const T& value)
  {
    void* ud = lua_newuserdata(L, sizeof(T));

    new (ud) T(value);

    luaL_setmetatable(L, B::class_name);
  }

  static void setMembers(lua_State* L)
  {
    if constexpr (HasMembersFunc<B>) {
      luaL_setfuncs(L, B::members(), 0);
    }
  }

  static void setProperties(lua_State* L)
  {
    if constexpr (HasPropertiesFunc<B>) {
      bind_properties* props = B::properties();
      LuaBindingSetProperties(L, props);
    }
  }

  static void setExtras(lua_State* L)
  {
    if constexpr (HasExtraMetaFunc<B>) {
      B::setExtraMeta(L);
    }
  }

  static int construct(lua_State* L)
  {
    if constexpr (HasCreateFunc<B>) {
      // Remove table from stack.
      lua_remove(L, 1);

      return B::create(L);
    }
    else {
      return luaL_error(L, "Can not create an instance of %s.", B::class_name);
    }
  }

  static int pairs(lua_State* L)
  {
    lua_remove(L, 1);
    lua_getglobal(L, "pairs");
    luaL_getmetatable(L, B::class_name);
    lua_pcall(L, 1, LUA_MULTRET, 0);
    // Lua 5.4 compat - pairs in 5.4 only returns 3, but 5.5 returns 4
    // The 4th returned from __pairs is the 'close' parameter.
#if LUA_VERSION_NUM <= 504
    lua_pushnil(L);
#endif
    return 4;
  }

  // Create metatable and register Lua constructor
  static void register_class(lua_State* L)
  {
    lua_newtable(L);  // Class access
    lua_newtable(L);  // Class access metatable

    luaL_newmetatable(L, B::class_name);

    setMembers(L);

    lua_pushcfunction(L, LuaBindingIndex);
    lua_setfield(L, 3, "__index");

    lua_pushcfunction(L, LuaBindingNewIndex);
    lua_setfield(L, 3, "__newindex");

    lua_newtable(L);  // __properties
    setProperties(L);
    lua_setfield(L, 3, "__properties");

    setExtras(L);

    lua_pushcfunction(L, pairs);
    lua_setfield(L, 3, "__pairs");  // Pairs called on instance

    lua_setfield(L, 2, "__index");  // Set metatable as __index

    lua_pushcfunction(L, construct);
    lua_setfield(L, 2, "__call");

    lua_pushcfunction(L, pairs);
    lua_setfield(L, 2, "__pairs");  // Pairs called on class

    lua_setmetatable(L, 1);
    lua_setglobal(L, B::class_name);
  }

  // Grab object pointer from the Lua stack
  static T& fromStack(lua_State* L, int index)
  {
    void* ud = luaL_checkudata(L, index, B::class_name);

    auto p = static_cast<T*>(ud);

    return *p;
  }

  static T& fromStackThrow(lua_State* L, int index)
  {
    void* ud = luaL_testudata(L, index, B::class_name);

    if (ud == nullptr)
      throw LuaException("Unexpected item on Lua stack.");

    auto p = static_cast<T*>(ud);

    return *p;
  }

  static bool isType(lua_State* L, int index)
  {
    return luaL_testudata(L, index, B::class_name) != nullptr;
  }
};

};  // namespace ManualBind

#endif  // LUA_BINDING_POD_H
