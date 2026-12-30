#ifndef __WIDGET_WEAK_BINDING_H
#define __WIDGET_WEAK_BINDING_H
#include "LuaBinding.h"
#include "Widget.h"
#include "WidgetBinding.h"
#include "lua.h"

using namespace ManualBind;

struct WidgetWeakBinding : public WeakBinding<WidgetWeakBinding, Widget> {
  static constexpr const char* class_name = "WidgetWeakRef";

  static luaL_Reg* members()
  {
    static luaL_Reg members[] = {{"lock", get_lock},
                                 {"__gc", destroy},
                                 {"__close", destroy},
                                 {nullptr, nullptr}};
    return members;
  };

  // Defined in WidgetBinding.cpp
  static int get_lock(lua_State* L);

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
    WidgetPtr w = fromStack(L, 1);

    if (!w) {
      // We could not get a shared pointer, as the referenced object has been
      // free'd
      lua_pushboolean(L, false);
    }
    else {
      lua_pushstring(L, w->get().c_str());
    }
    return 1;
  }

  static int set_name(lua_State* L)
  {
    CheckArgCount(L, 3);
    WidgetPtr w = fromStack(L, 1);

    if (!w) {
      lua_pushboolean(L, false);
      return 1;
    }

    w->set(lua_tostring(L, 3));
    lua_pushboolean(L, true);
    return 1;
  }

  static int get_valid(lua_State* L)
  {
    CheckArgCount(L, 2);
    bool expired = isExpired(L, 1);
    lua_pushboolean(L, !expired);
    return 1;
  }
};

#endif  // __WIDGET_WEAK_BINDING_H
