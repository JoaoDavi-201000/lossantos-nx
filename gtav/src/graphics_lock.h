#pragma once
#include <cstdint>
#include <string_view>
#include <rex/cvar.h>

// Compatibility names for old profiles. No writable storage, including hot reload.
#define GTAV_FIXED_OPTION(name, type, kind, value, text) \
    static constexpr type name = value; \
    static auto fixed_reg_##name = ::rex::cvar::FlagRegistrar({ \
        #name, ::rex::cvar::FlagType::kind, "GTAV", "Fixed by GraphicsLock: " text, \
        [](std::string_view requested) { return requested == text; }, \
        []() { return text; }, [](std::string_view) {}, \
        ::rex::cvar::Lifecycle::kInitOnly, {}, text, false})
