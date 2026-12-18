#pragma once

/**
 * @file result.hpp
 * @brief Tipo de retorno para operações que podem falhar.
 */

#include <expected>
#include <optional>
#include <type_traits>

/**
 * @brief Resultado de uma operação que pode falhar.
 *
 * std::optional<T> se E é void; std::expected<T, E> caso contrário;
 * T puro quando Safe é false.
 */
template <typename T, typename E = void, bool Safe = true>
using Result =
    std::conditional_t<
        Safe,
        std::conditional_t<
            std::is_void_v<E>,
            std::optional<T>,
            std::expected<T, E>
        >,
        T
    >;

namespace result {

template <typename E>
constexpr std::unexpected<E> err(E error)
{
    return std::unexpected<E>{ std::move(error) };
}

constexpr std::nullopt_t none()
{
    return std::nullopt;
}

}