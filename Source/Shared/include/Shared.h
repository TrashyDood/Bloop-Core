#pragma once

#include "IOUtils.h"

#include <chrono>
#include <cstdint>
#include <filesystem>
#include <iterator>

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

template <typename TIterator>
class RangeView
{
    TIterator firstIterator;
    TIterator lastIterator;

public:
    RangeView(TIterator first, TIterator last) : firstIterator(first), lastIterator(last) { }

    TIterator begin() const { return firstIterator; }
    TIterator end() const { return lastIterator; }
    decltype(auto) operator[](const std::size_t index) const { return firstIterator[index]; }
    std::size_t Count() const { return static_cast<std::size_t>(std::distance(firstIterator, lastIterator)); }
};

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