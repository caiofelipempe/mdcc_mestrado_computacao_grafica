#pragma once

/**
 * @file metrics.hpp
 * @brief Erro entre a curvatura estimada e a curvatura analítica.
 */

#include "estimators.hpp"
#include "surfaces.hpp"

#include <vector>

namespace curvature
{
    /**
     * @brief Curvatura analítica em cada vértice.
     *
     * Vértices fora da superfície (malha com ruído) usam o valor no ponto projetado
     * por projectToSurface().
     */
    std::vector<double> exactValues(const Surface &surface, const Mesh3d &mesh, Quantity quantity);

    /** @brief Estatísticas do erro absoluto |estimado - exato| nos vértices interiores. */
    struct ErrorStats
    {
        int count = 0;        ///< Vértices interiores com valor finito.
        int invalid = 0;      ///< Vértices interiores com NaN ou infinito.
        double meanAbs = 0.0; ///< Erro absoluto médio.
        double rmse = 0.0;    ///< Raiz do erro quadrático médio.
        double maxAbs = 0.0;  ///< Maior erro absoluto.
    };

    /**
     * @brief Calcula as estatísticas de erro.
     *
     * Vértices de borda são ignorados; valores não finitos contam apenas em ErrorStats::invalid.
     */
    ErrorStats computeErrors(const std::vector<double> &estimated,
                             const std::vector<double> &exact,
                             const std::vector<bool> &boundary);

} // namespace curvature
