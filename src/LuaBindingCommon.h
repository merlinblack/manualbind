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

#ifndef LUA_BINDING_COMMON_H
#define LUA_BINDING_COMMON_H
#include <concepts>
#include <lua.hpp>

namespace ManualBind {

// helper structs
struct bind_properties {
  const char* name;
  lua_CFunction getter;
  lua_CFunction setter;
};

// concepts for detecting user binding functions
template <typename Binding>
concept HasMembersFunc = requires() {
  { Binding::members() } -> std::same_as<luaL_Reg*>;
};

template <typename Binding>
concept HasPropertiesFunc = requires() {
  { Binding::properties() } -> std::same_as<bind_properties*>;
};

template <typename Binding>
concept HasExtraMetaFunc = requires(lua_State* L) {
  { Binding::setExtraMeta(L) } -> std::same_as<void>;
};

template <typename Binding>
concept HasCreateFunc = requires(lua_State* L) {
  { Binding::create(L) } -> std::same_as<int>;
};

// Called when Lua object is indexed: obj[ndx]
int LuaBindingIndex(lua_State* L);

// Called whe Lua object index is assigned: obj[ndx] = blah
int LuaBindingNewIndex(lua_State* L);

// Gets the table of extra values assigned to an instance.
int LuaBindingGetExtraValuesTable(lua_State* L, int index);

// Creates a lua table of functions to get and/or set properties.
void LuaBindingSetProperties(lua_State* L, bind_properties* properties);

// If the object at 'index' is a userdata with a metatable containing a
// __upcast function, then replaces the userdata at 'index' in the stack with
// the result of calling __upcast. Otherwise the object at index is replaced
// with nil.
int LuaBindingUpCast(lua_State* L, int index);

// Check the number of arguments are as expected.
// Throw an error if not.
void CheckArgCount(lua_State* L, int expected);

int pairs_impl(lua_State* L, const char* class_name);

};  // namespace ManualBind

#endif  // LUA_BINDING_COMMON_H
