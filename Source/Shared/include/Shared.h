#pragma once

#include "IOUtils.h"

#include <chrono>
#include <cstdint>
#include <filesystem>

#include "Vector.h"
#include "Matrix.h"
#include "Quaternion.h"
#include "Box.h"

#define SMALL_NUMBER    1e-6f
#define BIG_NUMBER      1e+6f

using namespace std::chrono_literals;

using Int8          = std::int8_t;
using Int16         = std::int16_t;
using Int32         = std::int32_t;
using Int64         = std::int64_t;
using UInt8         = std::uint8_t;
using UInt16        = std::uint16_t;
using UInt32        = std::uint32_t;
using UInt64        = std::uint64_t;
using Vec2f         = Vector<2, float>;
using Vec3f         = Vector<3, float>;
using Vec4f         = Vector<4, float>;
using Vec2i         = Vector<2, Int32>;
using Vec3i         = Vector<3, Int32>;
using Vec4i         = Vector<4, Int32>;
using Box2i         = Box<2, Int32>;
using Box2f         = Box<2, float>;
using Box3i         = Box<3, Int32>;
using Box3f         = Box<3, float>;
using Color3f       = Vec3f;
using Color4f       = Vec4f;
using Mat3f         = Matrix<3, 3, float>;
using Mat4f         = Matrix<4, 4, float>;
using Quatf         = Quaternion<float>;
using TimeDuration  = std::chrono::duration<float>;

// Measured in hertz (Hz), which is cycles per second.
inline constexpr TimeDuration GetFrequency(const float frequency) { return 1.0s / frequency; }

// Compares a type against a set of types during compile-time.
template <typename T, typename... TTypes>
static constexpr bool IsAnyOf = (std::is_same_v<T, std::decay_t<TTypes>> || ...);

template <typename... TTypes>
struct TypeList {};

template <typename TSubset, typename TSuperset>
static constexpr bool AllAreAnyOf = false;

// Compares two sets of types during compile-time.
template <typename... TSubset, typename... TSuperset>
static constexpr bool AllAreAnyOf<TypeList<TSubset...>, TypeList<TSuperset...>> = (IsAnyOf<TSubset, TSuperset...> && ...);

namespace Colors
{
    inline constexpr Color4f Black          {0.f, 0.f, 0.f, 1.f};
    inline constexpr Color4f White          {1.f, 1.f, 1.f, 1.f};
    inline constexpr Color4f Red            {1.f, 0.f, 0.f, 1.f};
    inline constexpr Color4f Green          {0.f, 1.f, 0.f, 1.f};
    inline constexpr Color4f Blue           {0.f, 0.f, 1.f, 1.f};
    inline constexpr Color4f Yellow         {1.f, 1.f, 0.f, 1.f};
    inline constexpr Color4f Cyan           {0.f, 1.f, 1.f, 1.f};
    inline constexpr Color4f Magenta        {1.f, 0.f, 1.f, 1.f};
    inline constexpr Color4f Gray           {0.5f, 0.5f, 0.5f, 1.f};
    inline constexpr Color4f Orange         {1.f, 0.5f, 0.f, 1.f};
    inline constexpr Color4f Purple         {0.5f, 0.f, 0.5f, 1.f};
    inline constexpr Color4f Transparent    {0.f, 0.f, 0.f, 0.f};
}