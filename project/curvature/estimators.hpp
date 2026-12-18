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

    /**
     * @brief Curvatura média pelos ângulos diedrais (fórmula de Steiner; Cohen-Steiner e Morvan 2003).
     *
     * H_i = 1/(4A_i) Σ_{e ∋ i} |e| θ_e, com θ_e o ângulo entre as normais das duas faces
     * da aresta e (positivo em aresta convexa) e A_i a área de Voronoi mista. Cada aresta
     * reparte |e| θ_e / 2 (a integral de H na sua vizinhança) igualmente entre as duas pontas.
     *
     * @return H por vértice; NaN nos vértices de borda.
     */
    std::vector<double> meanDihedralAngle(const Mesh3d &mesh);

    /**
     * @brief Curvatura gaussiana por ajuste de quádrica (jet de grau 2; Cazals e Pouget 2005).
     *
     * No referencial tangente do vértice (normal n_i), ajusta por mínimos quadrados
     * h(x, y) = c0 + c1 x + c2 y + c3 x²/2 + c4 xy + c5 y²/2 aos vértices do 2-anel e
     * calcula a curvatura do gráfico em (0, 0):
     * K = (h_xx h_yy - h_xy²) / (1 + h_x² + h_y²)².
     *
     * @return K por vértice; NaN nos vértices de borda ou com menos de 6 pontos no 2-anel.
     */
    std::vector<double> gaussianQuadricFit(const Mesh3d &mesh);

    /**
     * @brief Curvatura média por ajuste de quádrica (mesmo ajuste de gaussianQuadricFit()).
     *
     * H = -((1 + h_y²) h_xx - 2 h_x h_y h_xy + (1 + h_x²) h_yy) / (2 (1 + h_x² + h_y²)^{3/2}),
     * com o sinal da convenção do projeto (H > 0 na esfera com normal para fora).
     */
    std::vector<double> meanQuadricFit(const Mesh3d &mesh);

    /**
     * @brief Curvatura gaussiana pelo tensor de curvatura por face (Rusinkiewicz 2004).
     *
     * Em cada face, o tensor 2x2 simétrico II satisfaz II·e = Δn em cada aresta e
     * (Δn = diferença das normais de vértice nas pontas), resolvido por mínimos quadrados.
     * O tensor de cada face é girado para o plano tangente de cada vértice e somado com
     * peso igual à parcela de Voronoi mista do canto. K = det II.
     *
     * As normais de vértice usam os pesos de Max (1999), com os quais o estimador é exato
     * em malhas inscritas numa esfera.
     *
     * @note Vértices de borda têm normais de anel incompleto; o erro dos vértices próximos
     *       à borda não diminui com o refinamento.
     * @return K por vértice; NaN nos vértices de borda.
     */
    std::vector<double> gaussianCurvatureTensor(const Mesh3d &mesh);

    /** @brief Curvatura média pelo tensor de curvatura (Rusinkiewicz 2004): H = tr II / 2. */
    std::vector<double> meanCurvatureTensor(const Mesh3d &mesh);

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
