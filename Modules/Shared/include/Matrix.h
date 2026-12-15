#pragma once

#ifndef ENGINE_MATRIX
#define ENGINE_MATRIX
#endif

#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>

template <glm::length_t TColumns, glm::length_t TRows, typename T, glm::qualifier Q = glm::packed_highp>
struct Matrix : public glm::mat<TColumns, TRows, T, Q>
{
    using Base = glm::mat<TColumns, TRows, T, Q>;
    using Vec3 = glm::vec<3, T, Q>;
    using Vec4 = glm::vec<4, T, Q>;
    using Quat = glm::qua<T, Q>;

    using Base::Base;

    Matrix() = default;
    Matrix(const Base &m) : Base(m) {}

    inline static constexpr Matrix identity = Matrix(static_cast<T>(1));
    inline static constexpr Matrix zero     = Matrix(static_cast<T>(0));

    [[nodiscard]] static Matrix Translation(const Vec3 &v)
    {
        static_assert(TColumns == 4 && TRows == 4);
        return Matrix(glm::translate(Base(1), v));
    }

    [[nodiscard]] static Matrix Scaling(const Vec3 &v)
    {
        static_assert(TColumns == 4 && TRows == 4);
        return Matrix(glm::scale(Base(1), v));
    }

    [[nodiscard]] static Matrix Rotation(const T radians, const Vec3 &axis)
    {
        static_assert(TColumns == 4 && TRows == 4);
        return Matrix(glm::rotate(Base(1), radians, axis));
    }

    [[nodiscard]] static Matrix Perspective(const T fovRadians, const T aspect, const T zNear, const T zFar)
    {
        static_assert(TColumns == 4 && TRows == 4);
        return Matrix(glm::perspective(fovRadians, aspect, zNear, zFar));
    }

    [[nodiscard]] static Matrix Ortho(const T left, const T right, const T bottom, const T top, const T zNear, const T zFar)
    {
        static_assert(TColumns == 4 && TRows == 4);
        return Matrix(glm::ortho(left, right, bottom, top, zNear, zFar));
    }

    [[nodiscard]] static Matrix LookAt(const Vec3 &from, const Vec3 &to, const Vec3 &up)
    {
        static_assert(TColumns == 4 && TRows == 4);
        return Matrix(glm::lookAt(from, to, up));
    }

    [[nodiscard]] static Matrix Transform(const Vec3 &position, const Quat &rotation)
    {
        static_assert(TColumns == 4 && TRows == 4);
        return Translation(position) * Matrix(glm::mat4_cast(rotation));
    }

    [[nodiscard]] static Matrix Transform(const Vec3 &position, const Quat &rotation, const Vec3 &scale)
    {
        static_assert(TColumns == 4 && TRows == 4);
        return Translation(position) * Matrix(glm::mat4_cast(rotation)) * Scaling(scale);
    }

    [[nodiscard]] Vec3 TransformVector(const Vec3 &v) const
    {
        static_assert(TColumns == 4 && TRows == 4);
        return Vec3(static_cast<const Base &>(*this) * Vec4(v, T(0)));
    }

    [[nodiscard]] Vec3 TransformPoint(const Vec3 &p) const
    {
        static_assert(TColumns == 4 && TRows == 4);
        return Vec3(static_cast<const Base &>(*this) * Vec4(p, T(1)));
    }
};

namespace glm
{
    template <length_t C, length_t R, typename T, qualifier Q>
    const T *value_ptr(const Matrix<C, R, T, Q> &m) { return glm::value_ptr(static_cast<const glm::mat<C, R, T, Q> &>(m)); }
}