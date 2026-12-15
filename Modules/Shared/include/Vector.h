#pragma once

#ifndef ENGINE_VECTOR
#define ENGINE_VECTOR
#endif

#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>

template <glm::length_t TLength, typename T, glm::qualifier Q = glm::packed_highp>
struct Vector : public glm::vec<TLength, T, Q>
{
    using Base = glm::vec<TLength, T, Q>;
    using Base::Base;

    Vector() = default;
    Vector(const Base &v) : Base(v) {}

    template <glm::length_t TIndex>
    [[nodiscard]] static constexpr Vector Axis(const int sign) noexcept
    {
        static_assert(TIndex < TLength);
        Vector v(static_cast<T>(0));
        v[TIndex] = static_cast<T>(sign);
        return v;
    }

    inline static constexpr Vector zero     = Vector(static_cast<T>(0));
    inline static constexpr Vector one      = Vector(static_cast<T>(1));
    inline static constexpr Vector right    = Axis<0>(1);
    inline static constexpr Vector left     = Axis<0>(-1);
    inline static constexpr Vector up       = Axis<1>(1);
    inline static constexpr Vector down     = Axis<1>(-1);
    inline static constexpr Vector forward  = Axis<2>(1);
    inline static constexpr Vector back     = Axis<2>(-1);

    [[nodiscard]] T Length() const                                  { return glm::length(AsBase()); }
    [[nodiscard]] T LengthSquared() const                           { return glm::dot(AsBase(), AsBase()); }
    [[nodiscard]] Vector Normalized() const                         { return glm::normalize(AsBase()); }
    [[nodiscard]] T Dot(const Vector &other) const                  { return glm::dot(AsBase(), other.AsBase()); }
    [[nodiscard]] T Distance(const Vector &other) const             { return glm::distance(AsBase(), other.AsBase()); }
    [[nodiscard]] Vector Lerp(const Vector &other, const T t) const { return glm::mix(AsBase(), other.AsBase(), t); }

    [[nodiscard]] Vector Cross(const Vector &other) const
    {
        static_assert(TLength == 3, "Cross requires a 3-component vector");
        return glm::cross(AsBase(), other.AsBase());
    }

    private:
        [[nodiscard]] const Base &AsBase() const { return *this; }
};

namespace glm
{
    template <length_t N, typename T, qualifier Q>
    T length(const Vector<N, T, Q> &v) { return glm::length(static_cast<const glm::vec<N, T, Q> &>(v)); }
}