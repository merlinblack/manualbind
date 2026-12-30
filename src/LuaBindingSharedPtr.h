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
//==============================================================================

#ifndef LUA_BINDING_SHARED_H
#define LUA_BINDING_SHARED_H
#include <lua.hpp>
#include <memory>

#include "LuaBindingCommon.h"
#include "LuaException.h"

namespace ManualBind {

template <typename T>
struct pointer_wrapper {
  bool alive;

  // This union allows us to have a trivial destructor
  union {
    std::shared_ptr<T> ptr;
  };

  explicit pointer_wrapper(std::shared_ptr<T> p) noexcept
      : alive(true), ptr(std::move(p))
  {
  }

  void destroy()
  {
    if (alive) {
      ptr.~shared_ptr();
      alive = false;
    }
  }

  // Trivial destructor. It does not matter that when Lua frees the
  // memory where this struct is kept, this destructor will not run.
  ~pointer_wrapper() = default;
};

// Shared pointer version
// ----------------------
// Use this for classes that need to be shared between C++ and Lua,
// or are expensive to copy. Think of it as like "by Reference".

// B - the binding class / struct
// T - the class you are binding to Lua.

template <class B, class T>
struct Binding {
  // Push the object on to the Lua stack
  static void push(lua_State* L, const std::shared_ptr<T>& sp)
  {
    if (sp == nullptr) {
      lua_pushnil(L);
      return;
    }

    void* ud = lua_newuserdata(L, sizeof(pointer_wrapper<T>));

    new (ud) pointer_wrapper<T>(sp);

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

    lua_pushcfunction(L, destroy);
    lua_setfield(L, 3, "__gc");

    lua_pushcfunction(L, destroy);
    lua_setfield(L, 3, "__close");

    lua_newtable(L);  // __properties
    setProperties(L);
    lua_setfield(L, 3, "__properties");

    setExtras(L);

    lua_pushcfunction(L, pairs);
    lua_setfield(L, 3, "__pairs");  // Pairs called on instance

    lua_setfield(L, 2, "__index");  // Set metatable as index table.

    lua_pushcfunction(L, construct);
    lua_setfield(L, 2, "__call");

    lua_pushcfunction(L, pairs);
    lua_setfield(L, 2, "__pairs");  // Pairs called on class

    lua_setmetatable(L, 1);
    lua_setglobal(L, B::class_name);
  }

  // Called when Lua object is garbage collected.
  // Also called when Lua object goes out of scope with the <close> annotation
  static int destroy(lua_State* L)
  {
    void* ud = luaL_checkudata(L, 1, B::class_name);

    auto pw = static_cast<pointer_wrapper<T>*>(ud);

    pw->destroy();

    return 0;
  }

  // Grab object shared pointer from the Lua stack
  static const std::shared_ptr<T>& fromStack(lua_State* L, int index)
  {
    void* ud = luaL_checkudata(L, index, B::class_name);

    auto pw = static_cast<pointer_wrapper<T>*>(ud);

    if (!pw->alive) {
      luaL_error(L, "Object is destroyed");
    }

    return pw->ptr;
  }

  static const std::shared_ptr<T>& fromStackThrow(lua_State* L, int index)
  {
    void* ud = luaL_testudata(L, index, B::class_name);

    if (ud == nullptr)
      throw LuaException("Unexpected item on Lua stack.");

    auto pw = static_cast<pointer_wrapper<T>*>(ud);

    if (!pw->alive) {
      throw LuaException("Object is destroyed");
    }

    return pw->ptr;
  }

  static bool isType(lua_State* L, int index)
  {
    return luaL_testudata(L, index, B::class_name) != nullptr;
  }
};

};  // namespace ManualBind

#endif  // LUA_BINDING_SHARED_H
