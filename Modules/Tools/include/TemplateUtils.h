#pragma once

#include <type_traits>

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

template <typename...>
struct AreUniqueTypes : std::true_type {};

template <typename T, typename... Rest>
struct AreUniqueTypes<T, Rest...>
    : std::bool_constant<
          !IsAnyOf<std::decay_t<T>, std::decay_t<Rest>...> &&
          AreUniqueTypes<Rest...>::value> {};
