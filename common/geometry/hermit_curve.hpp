// hermit_curve.hpp — curva cúbica de Hermite por blending functions
//
// Dados os pontos extremos P0, P1 e as tangentes T0, T1, a curva é
//
//     P(t) = H0(t) P0 + H1(t) P1 + H2(t) T0 + H3(t) T1,   t em [0, 1]
//
// com as blending functions (funções de mistura):
//
//     H0(t) =  2t³ - 3t² + 1      peso de P0   (H0(0) = 1, H0(1) = 0)
//     H1(t) = -2t³ + 3t²          peso de P1   (H1(0) = 0, H1(1) = 1)
//     H2(t) =   t³ - 2t² + t      peso de T0   (H2'(0) = 1)
//     H3(t) =   t³ -  t²          peso de T1   (H3'(1) = 1)
//
// Assim P(0) = P0, P(1) = P1, P'(0) = T0 e P'(1) = T1.
#pragma once

#include "algebric_vector.hpp"

#include <array>
#include <cstddef>
#include <vector>

namespace geometry
{
    // Os 4 pesos {H0, H1, H2, H3} no parâmetro t.
    inline std::array<float, 4> hermiteBlend(float t)
    {
        const float t2 = t * t, t3 = t2 * t;
        return {
            2 * t3 - 3 * t2 + 1,
            -2 * t3 + 3 * t2,
            t3 - 2 * t2 + t,
            t3 - t2,
        };
    }

    // Derivadas dos pesos {H0', H1', H2', H3'}, usadas para a tangente da curva.
    inline std::array<float, 4> hermiteBlendDerivative(float t)
    {
        const float t2 = t * t;
        return {
            6 * t2 - 6 * t,
            -6 * t2 + 6 * t,
            3 * t2 - 4 * t + 1,
            3 * t2 - 2 * t,
        };
    }

    // Funciona com qualquer vetor (Vec2f, Vec3f, ...).
    template <class Vec>
    struct HermiteCurve
    {
        Vec p0, p1; // pontos extremos
        Vec t0, t1; // tangentes em p0 e p1

        // Ponto da curva em t.
        Vec point(float t) const
        {
            auto [h0, h1, h2, h3] = hermiteBlend(t);
            return p0 * h0 + p1 * h1 + t0 * h2 + t1 * h3;
        }

        // Tangente (derivada) da curva em t.
        Vec tangent(float t) const
        {
            auto [h0, h1, h2, h3] = hermiteBlendDerivative(t);
            return p0 * h0 + p1 * h1 + t0 * h2 + t1 * h3;
        }

        // n + 1 pontos igualmente espaçados em t, de p0 até p1.
        std::vector<Vec> sample(std::size_t n) const
        {
            std::vector<Vec> pts;
            for (std::size_t i = 0; i <= n; ++i)
                pts.push_back(point(float(i) / float(n)));
            return pts;
        }
    };

    using HermiteCurve2f = HermiteCurve<Vec2f>;
    using HermiteCurve3f = HermiteCurve<Vec3f>;

} // namespace geometry
