#pragma once

#include <glm/glm.hpp>

template <glm::length_t TLength, typename T, glm::qualifier Q = glm::packed_highp>
struct Box
{
    using Vec = glm::vec<TLength, T, Q>;
    using VecF = glm::vec<TLength, float, Q>;

    Vec position,
        dimensions;

    Box() = default;

    [[nodiscard]] T Area() const noexcept { return dimensions.x * dimensions.y; }
    [[nodiscard]] T Width() const noexcept { return dimensions.x; }
    [[nodiscard]] T Height() const noexcept { return dimensions.y; }
    [[nodiscard]] T Size() const noexcept { return static_cast<T>(glm::length(VecF(dimensions))); }
    [[nodiscard]] T X() const noexcept { return position.x; }
    [[nodiscard]] T Y() const noexcept { return position.y; }
    [[nodiscard]] Vec Center() const noexcept
    {
        return position + dimensions / static_cast<T>(2);
    }
};