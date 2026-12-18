#include "metrics.hpp"

#include <algorithm>
#include <cmath>

namespace curvature
{
    std::vector<double> exactValues(const Surface &surface, const Mesh3d &mesh, Quantity quantity)
    {
        std::vector<double> exact;
        exact.reserve(mesh.vertexCount());

        for (const auto &p : mesh.vertices())
        {
            const Vec3d onSurface = projectToSurface(surface, p);
            exact.push_back(quantity == Quantity::Gaussian
                                ? exactGaussianCurvature(surface, onSurface)
                                : exactMeanCurvature(surface, onSurface));
        }

        return exact;
    }

    ErrorStats computeErrors(const std::vector<double> &estimated,
                             const std::vector<double> &exact,
                             const std::vector<bool> &boundary)
    {
        ErrorStats s;
        double sumAbs = 0.0, sumSquares = 0.0;

        for (std::size_t i = 0; i < estimated.size(); ++i)
        {
            if (boundary[i])
                continue;

            if (!std::isfinite(estimated[i]))
            {
                ++s.invalid;
                continue;
            }

            const double e = std::abs(estimated[i] - exact[i]);
            sumAbs += e;
            sumSquares += e * e;
            s.maxAbs = std::max(s.maxAbs, e);
            ++s.count;
        }

        if (s.count > 0)
        {
            s.meanAbs = sumAbs / s.count;
            s.rmse = std::sqrt(sumSquares / s.count);
        }

        return s;
    }

} // namespace curvature
