#include <catch2/catch_test_macros.hpp>
#include "LuaBinding.h"

void run(lua_State* L, const char* code);

using namespace ManualBind;

class DestructCounter {
  int* count;

 public:
  explicit DestructCounter(int* destruct_counter) : count(destruct_counter) {}
  ~DestructCounter()
  {
    if (count) {
      *count = *count + 1;
    }
  }
};

struct DestructCounterBinding
    : public Binding<DestructCounterBinding, DestructCounter> {
  static constexpr const char* class_name = "DestructCounter";
};

using DestructCounterPtr = std::shared_ptr<DestructCounter>;

TEST_CASE("Calling __gc more than once only destructs once.")
{
  lua_State* L = luaL_newstate();

  DestructCounterBinding::register_class(L);

  int destruct_counter = 0;

  DestructCounterPtr p = std::make_shared<DestructCounter>(&destruct_counter);

  DestructCounterBinding::push(L, p);
  lua_setglobal(L, "p");
  p.reset();

  run(L, "p:__gc()");
  run(L, "p:__gc()");

  // __gc will be called a third time in lua_close.
  lua_close(L);

  REQUIRE(destruct_counter == 1);
}

TEST_CASE("Use after __gc throws LuaException")
{
  lua_State* L = luaL_newstate();

  DestructCounterBinding::register_class(L);

  int destruct_counter = 0;

  DestructCounterPtr p = std::make_shared<DestructCounter>(&destruct_counter);

  DestructCounterBinding::push(L, p);
  lua_setglobal(L, "p");
  p.reset();

  run(L, "p:__gc()");
  lua_getglobal(L, "p");

  REQUIRE_THROWS_AS(DestructCounterBinding::fromStackThrow(L, 1), LuaException);

  lua_close(L);

  REQUIRE(destruct_counter == 1);
}
