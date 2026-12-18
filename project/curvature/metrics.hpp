#pragma once

// Comparação entre a curvatura estimada e a exata.

#include "estimators.hpp"
#include "surfaces.hpp"

#include <vector>

namespace curvature
{
    // Curvatura exata em cada vértice. Vértices fora da superfície (malha com
    // ruído) usam o valor no ponto projetado.
    std::vector<double> exactValues(const Surface &surface, const Mesh3d &mesh, Quantity quantity);

    struct ErrorStats
    {
        int count = 0;        // vértices interiores avaliados
        int invalid = 0;      // NaN ou infinito em vértice interior (estabilidade)
        double meanAbs = 0.0; // erro absoluto médio
        double rmse = 0.0;    // raiz do erro quadrático médio
        double maxAbs = 0.0;  // maior erro absoluto
    };

    // Ignora vértices de borda. Valores inválidos entram só em `invalid`.
    ErrorStats computeErrors(const std::vector<double> &estimated,
                             const std::vector<double> &exact,
                             const std::vector<bool> &boundary);

} // namespace curvature
