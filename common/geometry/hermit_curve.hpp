#pragma once

/**
 * @file hermit_curve.hpp
 * @brief Curvas de Hermite cúbicas e deformação de volume por funções de Hermite.
 */

#include "algebric_vector.hpp"

#include <array>
#include <cstddef>
#include <vector>

namespace geometry
{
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

    template <class Vec>
    struct HermiteCurve
    {
        Vec p0, p1;
        Vec t0, t1;

        Vec point(float t) const
        {
            auto [h0, h1, h2, h3] = hermiteBlend(t);
            return p0 * h0 + p1 * h1 + t0 * h2 + t1 * h3;
        }

        Vec tangent(float t) const
        {
            auto [h0, h1, h2, h3] = hermiteBlendDerivative(t);
            return p0 * h0 + p1 * h1 + t0 * h2 + t1 * h3;
        }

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

    struct HermiteVolume
    {
        std::array<Vec3f, 3> t0{Vec3f{1.0f, 0.0f, 0.0f}, Vec3f{0.0f, 1.0f, 0.0f}, Vec3f{0.0f, 0.0f, 1.0f}};
        std::array<Vec3f, 3> t1{Vec3f{1.0f, 0.0f, 0.0f}, Vec3f{0.0f, 1.0f, 0.0f}, Vec3f{0.0f, 0.0f, 1.0f}};

        Vec3f point(const Vec3f &q) const
        {
            Vec3f r{0.0f, 0.0f, 0.0f};
            for (int k = 0; k < 3; ++k)
            {
                const auto h = hermiteBlend(q[k]);
                r[k] += h[1];
                r = r + t0[k] * h[2] + t1[k] * h[3];
            }
            return r;
        }
    };

} // namespace geometry