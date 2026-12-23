//+--------------------------------------------------------------------------
//
// File:        ArduinoJson.h (host test shim)
//
// NightDriverStrip - (c) 2026 Robert Lipe.  All Rights Reserved.
//
// This file is part of the NightDriver software project.
//
//    NightDriver is free software: you can redistribute it and/or modify
//    it under the terms of the GNU General Public License as published by
//    the Free Software Foundation, either version 3 of the License, or
//    (at your option) any later version.
//
//    NightDriver is distributed in the hope that it will be useful,
//    but WITHOUT ANY WARRANTY; without even the implied warranty of
//    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
//    GNU General Public License for more details.
//
//    You should have received a copy of the GNU General Public License
//    along with Nightdriver.  It is normally found in copying.txt
//    If not, see <https://www.gnu.org/licenses/>.
//
//---------------------------------------------------------------------------

#pragma once

#include <type_traits>

struct JsonValueStub
{
    template <typename T>
    bool is() const { return false; }

    template <typename T>
    T as() const { return T{}; }

    template <typename T>
    T operator|(const T& fallback) const { return fallback; }

    template <typename T>
    T to() const { return T{}; }

    template <typename T>
    JsonValueStub& operator=(const T&) { return *this; }

    template <typename T>
    bool set(const T&) { return true; }

    operator float() const { return 0.0f; }
    operator double() const { return 0.0; }
    operator int() const { return 0; }
    operator unsigned int() const { return 0; }
    operator long() const { return 0; }
    operator unsigned long() const { return 0; }
    operator bool() const { return false; }

    template <typename EnumT>
    requires std::is_enum_v<EnumT>
    explicit operator EnumT() const { return static_cast<EnumT>(0); }
};

struct JsonObjectConst
{
    JsonValueStub operator[](const char*) const { return {}; }
};

struct JsonObject
{
    mutable JsonValueStub _stub;
    JsonValueStub& operator[](const char*) { return _stub; }
};

struct JsonArrayConst {};
struct JsonArray {};
struct JsonVariant : JsonValueStub {};
struct JsonVariantConst : JsonValueStub {};

struct JsonDocument
{
    JsonObject _root;
    template <typename T>
    T to() { return _root; }
    JsonValueStub& operator[](const char* key) { return _root[key]; }
    void clear() {}
    size_t memoryUsage() const { return 0; }
    bool overflowed() const { return false; }
};

namespace ArduinoJson
{
    template <typename T, typename Enable = void>
    struct Converter;
}

inline JsonDocument CreateJsonDocument() { return {}; }
inline bool SetIfNotOverflowed(const JsonDocument&, JsonObject&, const char*) { return true; }
