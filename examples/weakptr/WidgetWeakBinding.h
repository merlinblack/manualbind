#ifndef __WIDGET_WEAK_BINDING_H
#define __WIDGET_WEAK_BINDING_H
#include "LuaBinding.h"
#include "Widget.h"
#include "WidgetBinding.h"
#include "lua.h"

// This is similar to how the standard Binding uses shared_ptr
// but has differences in how it is copied, requiring a move and copy
// constructor.
template <typename T>
struct weak_ptr_wrapper {
  bool alive;

  union {
    std::weak_ptr<T> ptr;
  };

  explicit weak_ptr_wrapper(const std::weak_ptr<T>& wp) noexcept
      : alive(true), ptr(std::move(wp))
  {
  }

  weak_ptr_wrapper(const weak_ptr_wrapper<T>& wp) noexcept
      : alive(wp.alive), ptr(wp.ptr)
  {
  }

  // The move constructor is importaint here, otherwise the copy constructor
  // will be used and the internals of weak_ptr will try adjusting a temporary
  // that has gone.
  weak_ptr_wrapper(weak_ptr_wrapper<T>&& wp) noexcept
      : alive(wp.alive), ptr(std::move(wp.ptr))
  {
  }

  weak_ptr_wrapper(const std::shared_ptr<T>& sp) noexcept : alive(true), ptr(sp)
  {
  }

  void destroy()
  {
    if (alive) {
      ptr.~weak_ptr();
      alive = false;
    }
  }

  ~weak_ptr_wrapper() {}
};

using WidgetWeakPtr = weak_ptr_wrapper<Widget>;

using namespace ManualBind;

struct WidgetWeakBinding : public PODBinding<WidgetWeakBinding, WidgetWeakPtr> {
  static constexpr const char* class_name = "WidgetWeakRef";

  static luaL_Reg* members()
  {
    static luaL_Reg members[] = {{"lock", get_lock},
                                 {"__gc", destroy_object},
                                 {"__close", destroy_object},
                                 {nullptr, nullptr}};
    return members;
  };

  // Defined in WidgetBinding.cpp
  static int get_lock(lua_State* L);

  static int destroy_object(lua_State* L)
  {
    WidgetWeakPtr ww = fromStack(L, 1);

    ww.destroy();

    return 0;
  }

  static bind_properties* properties()
  {
    static bind_properties properties[] = {{"name", get_name, set_name},
                                           {"valid", get_valid, nullptr},
                                           {nullptr, nullptr, nullptr}};
    return properties;
  }

  // Property getters and setters

  static int get_name(lua_State* L)
  {
    CheckArgCount(L, 2);
    WidgetWeakPtr ww = fromStack(L, 1);

    if (!ww.alive) {
      luaL_error(L, "The weak pointer is destructed");
    }

    WidgetPtr ws = ww.ptr.lock();

    if (!ws) {
      // We could not get a shared pointer, as the referenced object has been
      // free'd
      lua_pushboolean(L, false);
    }
    else {
      lua_pushstring(L, ws->get().c_str());
    }
    return 1;
  }

  static int set_name(lua_State* L)
  {
    CheckArgCount(L, 3);
    WidgetWeakPtr ww = fromStack(L, 1);

    if (!ww.alive) {
      luaL_error(L, "The weak pointer is destructed");
    }

    WidgetPtr ws = ww.ptr.lock();

    if (!ws) {
      lua_pushboolean(L, false);
      return 1;
    }

    ws->set(lua_tostring(L, 3));
    lua_pushboolean(L, true);
    return 1;
  }

  static int get_valid(lua_State* L)
  {
    CheckArgCount(L, 2);
    WidgetWeakPtr ww = fromStack(L, 1);

    if (!ww.alive) {
      luaL_error(L, "The weak pointer is destructed");
    }

    // Note that with 'expired()', if it returns false,
    // keep in mind another thread might *expire* the pointer
    // as soon as expired() returns. See online for notes about
    // weak_ptr.expired()
    lua_pushboolean(L, !ww.ptr.expired());
    return 1;
  }
};

#endif  // __WIDGET_WEAK_BINDING_H
