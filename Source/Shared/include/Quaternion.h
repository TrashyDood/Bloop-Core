#pragma once

#ifndef ENGINE_QUATERNION
#define ENGINE_QUATERNION
#endif

#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/gtc/type_ptr.hpp>

template <typename T, glm::qualifier Q = glm::packed_highp>
struct Quaternion : public glm::qua<T, Q>
{
    using Base = glm::qua<T, Q>;
    using Vec3 = glm::vec<3, T, Q>;

    using Base::Base;

    Quaternion() = default;
    Quaternion(const Base &q) : Base(q) {}

    inline static constexpr Quaternion identity = Quaternion(static_cast<T>(1), static_cast<T>(0), static_cast<T>(0), static_cast<T>(0));

    [[nodiscard]] static constexpr Quaternion FromAxisAngle(const T radians, const Vec3 &axis)
    {
        return Quaternion(glm::angleAxis(radians, axis));
    }

    [[nodiscard]] static constexpr Quaternion FromEuler(const Vec3 &eulerRadians)
    {
        return Quaternion(Base(eulerRadians));
    }

    [[nodiscard]] static constexpr Quaternion LookRotation(const Vec3 &direction, const Vec3 &up)
    {
        return Quaternion(glm::quatLookAt(glm::normalize(direction), up));
    }

    [[nodiscard]] static constexpr Quaternion LookAt(const Vec3 &from, const Vec3 &to, const Vec3 &up)
    {
        return LookRotation(to - from, up);
    }
};