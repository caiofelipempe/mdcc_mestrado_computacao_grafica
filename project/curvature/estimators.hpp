#pragma once

// Estimadores de curvatura por vértice.
//
// Todos recebem só a malha (nunca a superfície analítica) e devolvem um valor
// por vértice. Em vértices de borda a curvatura não está definida: o valor é NaN.
//
// Para adicionar um estimador novo: escreva a função aqui e inclua uma linha
// em allEstimators() (estimators.cpp). Benchmark e visualizador passam a usá-lo.

#include "mesh.hpp"

#include <vector>

namespace curvature
{
    using geometry::Mesh3d;

    enum class Quantity
    {
        Gaussian, // K = k1 * k2
        Mean,     // H = (k1 + k2) / 2
    };

    const char *quantityName(Quantity q);

    // K pelo déficit angular: K_i = (2π - Σ θ) / A_i, com A_i a área de Voronoi mista
    std::vector<double> gaussianAngleDefect(const Mesh3d &mesh);

    // H pelo Laplaciano cotangente: Δx_i = (1 / 2A_i) Σ_j (cot α_ij + cot β_ij)(x_j - x_i),
    // H_i = |Δx_i| / 2, positivo quando Δx aponta contra a normal (esfera: H = 1/r)
    std::vector<double> meanCotangentLaplacian(const Mesh3d &mesh);

    struct Estimator
    {
        const char *name;
        Quantity quantity;
        std::vector<double> (*compute)(const Mesh3d &mesh);
    };

    const std::vector<Estimator> &allEstimators();

} // namespace curvature
