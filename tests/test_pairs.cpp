#include <catch2/catch_test_macros.hpp>
#include "LuaBinding.h"
#include "LuaBindingCommon.h"
#include "LuaRef.h"
#include "lauxlib.h"

void run(lua_State* L, const char* code);

using namespace ManualBind;

class Basic {};

struct BasicBinding : public Binding<BasicBinding, Basic> {
  static constexpr const char* class_name = "Basic";

  static luaL_Reg* members()
  {
    static luaL_Reg members[] = {{"myfunc", myfunc}, {nullptr, nullptr}};
    return members;
  }

  static int myfunc(lua_State* L)
  {
    CheckArgCount(L, 1);
    return 0;
  }
};

using BasicPtr = std::shared_ptr<Basic>;

TEST_CASE("Pairs meta method returns interator for members and metamethods")
{
  lua_State* L = luaL_newstate();

  luaL_openlibs(L);

  BasicBinding::register_class(L);

  BasicPtr bp = std::make_shared<Basic>();

  // Give
  BasicBinding::push(L, bp);
  lua_setglobal(L, "bp");

  run(L,
      "list = {}\n"
      "n = 0\n"
      "for k,v in pairs(bp) do\n"
      "  list[k] = type(v)\n"
      "  n = n + 1\n"
      "end\n");

  LuaRef list(L, "list");

  std::string t;

  t = std::string(list["__pairs"]);
  REQUIRE(t == "function");

  t = std::string(list["__name"]);
  REQUIRE(t == "string");

  t = std::string(list["__properties"]);
  REQUIRE(t == "table");

  t = std::string(list["__index"]);
  REQUIRE(t == "function");

  t = std::string(list["__newindex"]);
  REQUIRE(t == "function");

  t = std::string(list["__close"]);
  REQUIRE(t == "function");

  t = std::string(list["__gc"]);
  REQUIRE(t == "function");

  t = std::string(list["myfunc"]);
  REQUIRE(t == "function");

  LuaRef count(L, "n");

  REQUIRE((int)count == 8);

  lua_close(L);
}
