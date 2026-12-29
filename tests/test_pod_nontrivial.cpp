#include <catch2/catch_test_macros.hpp>
#include <lua.hpp>
#include <sstream>
#include "LuaBinding.h"
#include "LuaRef.h"
#include "lauxlib.h"

void run(lua_State* L, const char* code);

using namespace ManualBind;

struct Small {
  int* _ptr;
  Small() : _ptr(nullptr) {}
  Small(int* ptr) : _ptr(ptr) {}
  ~Small()
  {
    // A non trivial destructor.
    // This might be the case when for example storing a weak pointer
    // in a PODBinding
    // Here we change the value pointed at to test that the destructor ran.
    if (_ptr) {
      *_ptr = 0xCAFE;
    }
  }
};

struct SmallPODbinding : public PODBinding<SmallPODbinding, Small> {
  static constexpr const char* class_name = "Small";
};

TEST_CASE("Small POD, automatically has a __gc metamethod")
{
  lua_State* L = luaL_newstate();

  SmallPODbinding::register_class(L);

  Small small;

  SmallPODbinding::push(L, small);
  lua_setglobal(L, "small");

  run(L, "cleanup_func = small['__gc']");

  LuaRef func(L, "cleanup_func");

  REQUIRE(func.isFunction());

  func = LuaRef::nil(L);
  lua_close(L);
}

TEST_CASE("Small POD's destructor is called")
{
  lua_State* L = luaL_newstate();

  SmallPODbinding::register_class(L);

  int test = 0xBEEF;

  Small small(&test);

  SmallPODbinding::push(L, small);
  lua_setglobal(L, "small");

  run(L, "small = nil");

  lua_gc(L, LUA_GCCOLLECT, 0);

  REQUIRE(test == 0xCAFE);

  lua_close(L);
}
