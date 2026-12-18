#pragma once

/**
 * @file estimators.hpp
 * @brief Estimadores discretos de curvatura por vértice.
 *
 * Os estimadores recebem apenas a malha e devolvem um valor por vértice.
 * Em vértices de borda a curvatura não está definida e o valor é NaN.
 */

#include "mesh.hpp"

#include <vector>

namespace curvature
{
    using geometry::Mesh3d;

    /** @brief Grandeza estimada. */
    enum class Quantity
    {
        Gaussian, ///< Curvatura gaussiana K = k1 k2.
        Mean,     ///< Curvatura média H = (k1 + k2) / 2.
    };

    /** @brief Nome curto da grandeza ("K" ou "H"). */
    const char *quantityName(Quantity q);

    /**
     * @brief Curvatura gaussiana pelo déficit angular.
     *
     * K_i = (2π - Σ_f θ_{i,f}) / A_i, com θ_{i,f} o ângulo do vértice i na face f
     * e A_i a área de Voronoi mista (Meyer et al. 2003).
     *
     * @param mesh Malha triangular.
     * @return K por vértice; NaN nos vértices de borda.
     */
    std::vector<double> gaussianAngleDefect(const Mesh3d &mesh);

    /**
     * @brief Curvatura média pelo Laplaciano cotangente (Meyer et al. 2003).
     *
     * Δx_i = 1/(2A_i) Σ_j (cot α_ij + cot β_ij)(x_j - x_i) = -2 H_i n_i e H_i = |Δx_i| / 2,
     * com sinal positivo quando Δx_i aponta contra a normal do vértice (esfera: H = 1/r).
     *
     * @param mesh Malha triangular.
     * @return H por vértice; NaN nos vértices de borda.
     */
    std::vector<double> meanCotangentLaplacian(const Mesh3d &mesh);

    /** @brief Descrição de um estimador para execução em lote. */
    struct Estimator
    {
        const char *name;                                   ///< Identificador usado nos CSVs.
        Quantity quantity;                                  ///< Grandeza estimada.
        std::vector<double> (*compute)(const Mesh3d &mesh); ///< Função que calcula o valor por vértice.
    };

    /** @brief Lista de todos os estimadores implementados. */
    const std::vector<Estimator> &allEstimators();

} // namespace curvature
