/**
 * @file test_meshes.cpp
 * @brief Testes dos patches paramétricos, das fórmulas de Dill, das malhas degradadas
 *        e dos indicadores de qualidade.
 */

#include "degradations.hpp"
#include "mesh_utils.hpp"
#include "patches.hpp"
#include "quality.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

using namespace curvature;

namespace
{
    int failures = 0; ///< Número de verificações que falharam.

    /** @brief Imprime o resultado de uma verificação e conta as falhas. */
    void check(bool ok, const char *what, double value)
    {
        std::printf("[%s] %s (valor: %g)\n", ok ? " ok " : "FALHOU", what, value);
        if (!ok)
            ++failures;
    }

    /** @brief Média de um indicador nos vértices interiores. */
    template <typename Get>
    double interiorMean(const Mesh3d &mesh, const std::vector<VertexQuality> &q, Get get)
    {
        const auto boundary = boundaryVertices(mesh);
        double sum = 0.0;
        int count = 0;
        for (std::size_t i = 0; i < q.size(); ++i)
            if (!boundary[i])
            {
                sum += get(q[i]);
                ++count;
            }
        return sum / count;
    }

    double meanMinAngle(const Mesh3d &m, const std::vector<VertexQuality> &q)
    { return interiorMean(m, q, [](const VertexQuality &v) { return v.minAngle; }); }

    double meanMaxAngle(const Mesh3d &m, const std::vector<VertexQuality> &q)
    { return interiorMean(m, q, [](const VertexQuality &v) { return v.maxAngle; }); }

    double meanQ(const Mesh3d &m, const std::vector<VertexQuality> &q)
    { return interiorMean(m, q, [](const VertexQuality &v) { return v.radiusRatioMean; }); }

    double meanAreaVariation(const Mesh3d &m, const std::vector<VertexQuality> &q)
    { return interiorMean(m, q, [](const VertexQuality &v) { return v.areaVariation; }); }

    double meanValenceDeviation(const Mesh3d &m, const std::vector<VertexQuality> &q)
    { return interiorMean(m, q, [](const VertexQuality &v) { return double(v.valenceDeviation); }); }

    /** @brief Plano z = 0 sobre [0, 1]² como patch de Bézier; Φ afim preserva a forma dos triângulos da rede. */
    PatchModel planePatch()
    {
        Patch patch;
        for (int i = 0; i < 4; ++i)
            for (int j = 0; j < 4; ++j)
                patch.G[i][j] = Vec3d{i / 3.0, j / 3.0, 0.0};
        return {"plano", 1, 1, {patch}};
    }

    /** @brief Maior distância entre cada vértice e Φ(s, t) de suas coordenadas paramétricas. */
    double distanceToSurface(const PatchModel &model, const PatchMesh &m)
    {
        double worst = 0.0;
        for (std::size_t i = 0; i < m.st.size(); ++i)
            worst = std::max(worst, (evaluate(model, m.st[i][0], m.st[i][1]).p - m.mesh.vertices()[i]).norm());
        return worst;
    }

} // namespace

int main()
{
    // ── Patches e fórmulas de Dill ─────────────────────────────────────────
    std::printf("Paraboloide z = (x^2 + y^2)/2: Dill x formulas do grafico\n");
    {
        const PatchModel model = makeParaboloidPatch();
        double errK = 0.0, errH = 0.0, errP = 0.0;
        for (double s : {0.1, 0.35, 0.5, 0.8})
            for (double t : {0.05, 0.5, 0.7})
            {
                const SurfacePoint x = evaluate(model, s, t);
                const double px = x.p[0], py = x.p[1];
                const double w = 1.0 + px * px + py * py; // 1 + fx² + fy², com fx = x e fy = y
                const double K = 1.0 / (w * w);
                const double H = (2.0 + px * px + py * py) / (2.0 * std::pow(w, 1.5)); // normal para cima
                errK = std::max(errK, std::abs(dillGaussianCurvature(x) - K));
                errH = std::max(errH, std::abs(dillMeanCurvature(x) - H));
                errP = std::max(errP, std::abs(x.p[2] - 0.5 * (px * px + py * py)));
            }
        check(errP < 1e-12, "o patch de Bezier e exatamente o paraboloide", errP);
        check(errK < 1e-12, "K de Dill = K exata", errK);
        check(errH < 1e-12, "H de Dill = H exata", errH);
    }

    std::printf("\nDerivadas analiticas x diferencas finitas\n");
    for (const PatchModel &model : {makeTeachingPatch(), makeTerrain(8)})
    {
        const double e = 1e-5;
        double worst = 0.0;
        for (double s : {0.13, 0.42, 0.77})
            for (double t : {0.21, 0.58, 0.9})
            {
                const SurfacePoint x = evaluate(model, s, t);
                auto P = [&](double ds, double dt) { return evaluate(model, s + ds, t + dt).p; };

                const Vec3d ps = (P(e, 0) - P(-e, 0)) * (1 / (2 * e));
                const Vec3d pt = (P(0, e) - P(0, -e)) * (1 / (2 * e));
                const Vec3d pss = (P(e, 0) - x.p * 2.0 + P(-e, 0)) * (1 / (e * e));
                const Vec3d ptt = (P(0, e) - x.p * 2.0 + P(0, -e)) * (1 / (e * e));
                const Vec3d pst = (P(e, e) - P(e, -e) - P(-e, e) + P(-e, -e)) * (1 / (4 * e * e));

                const double scale = 1.0 + x.pss.norm() + x.ptt.norm();
                worst = std::max({worst, (ps - x.ps).norm() / scale, (pt - x.pt).norm() / scale,
                                  (pss - x.pss).norm() / scale, (ptt - x.ptt).norm() / scale,
                                  (pst - x.pst).norm() / scale});
            }

        char what[96];
        std::snprintf(what, sizeof(what), "%s: derivadas conferem", model.name.c_str());
        check(worst < 1e-3, what, worst);
    }

    std::printf("\nTerreno: patches vizinhos se encontram (C0 e C1)\n");
    {
        const PatchModel terrain = makeTerrain(8);
        double gap = 0.0, kink = 0.0;
        for (int i = 1; i < 8; ++i)
            for (double t : {0.1, 0.33, 0.6})
            {
                const double s = i / 8.0;
                const SurfacePoint left = evaluate(terrain, s - 1e-12, t), right = evaluate(terrain, s, t);
                gap = std::max(gap, (left.p - right.p).norm());
                kink = std::max(kink, (left.ps - right.ps).norm());
            }
        check(gap < 1e-9, "mesma posicao na fronteira", gap);
        check(kink < 1e-6, "mesma tangente na fronteira", kink);
    }

    // ── Degradações e indicadores: cada fator altera o indicador esperado ──
    std::printf("\nMalha regular no plano: valores ideais\n");
    const PatchModel plane = planePatch();
    const PatchMesh regular = makeDegradedMesh(plane, 3, {});
    const auto q0 = vertexQuality(regular.mesh);
    std::printf("  %zu vertices, chi = %d\n", regular.mesh.vertexCount(), eulerCharacteristic(regular.mesh));
    check(std::abs(meanMinAngle(regular.mesh, q0) - 60.0) < 3.0, "angulo minimo ~ 60", meanMinAngle(regular.mesh, q0));
    check(meanQ(regular.mesh, q0) > 0.99, "q ~ 1", meanQ(regular.mesh, q0));
    check(meanAreaVariation(regular.mesh, q0) < 1.01, "variacao de area ~ 1", meanAreaVariation(regular.mesh, q0));
    check(meanValenceDeviation(regular.mesh, q0) == 0.0, "valencia 6 no interior", meanValenceDeviation(regular.mesh, q0));
    check(eulerCharacteristic(regular.mesh) == 1, "chi = 1 (disco)", eulerCharacteristic(regular.mesh));

    std::printf("\nAnisotropia > 1: agulhas\n");
    {
        Degradation d;
        d.anisotropy = 4.0;
        const PatchMesh m = makeDegradedMesh(plane, 3, d);
        const auto q = vertexQuality(m.mesh);
        const double ratio = double(m.mesh.vertexCount()) / regular.mesh.vertexCount();
        check(meanMinAngle(m.mesh, q) < 20.0, "angulo minimo < 20", meanMinAngle(m.mesh, q));
        check(meanMaxAngle(m.mesh, q) < 90.0, "sem tampas (angulo maximo < 90)", meanMaxAngle(m.mesh, q));
        check(std::abs(ratio - 1.0) < 0.15, "numero de vertices quase igual", ratio);
        check(meanValenceDeviation(m.mesh, q) == 0.0, "conectividade igual (valencia 6)", meanValenceDeviation(m.mesh, q));
    }

    std::printf("\nAnisotropia < 1: tampas\n");
    {
        Degradation d;
        d.anisotropy = 0.25;
        const PatchMesh m = makeDegradedMesh(plane, 3, d);
        const auto q = vertexQuality(m.mesh);
        const double ratio = double(m.mesh.vertexCount()) / regular.mesh.vertexCount();
        check(meanMaxAngle(m.mesh, q) > 120.0, "angulo maximo > 120", meanMaxAngle(m.mesh, q));
        check(std::abs(ratio - 1.0) < 0.15, "numero de vertices quase igual", ratio);
    }

    std::printf("\nVariacao de tamanho\n");
    {
        Degradation d;
        d.sizeRatio = 8.0;
        const PatchMesh m = makeDegradedMesh(plane, 3, d);
        const auto q = vertexQuality(m.mesh);
        double smallest = 1e30, largest = 0.0;
        for (const auto &f : m.mesh.faces())
        {
            const auto &V = m.mesh.vertices();
            const double a = triangleArea(V[f.indices[0]], V[f.indices[1]], V[f.indices[2]]);
            smallest = std::min(smallest, a);
            largest = std::max(largest, a);
        }
        check(largest / smallest > 6.0, "maior / menor area de triangulo ~ 8", largest / smallest);
        check(m.mesh.vertexCount() == regular.mesh.vertexCount(), "mesmos vertices", m.mesh.vertexCount());
        check(meanValenceDeviation(m.mesh, q) == 0.0, "conectividade igual", meanValenceDeviation(m.mesh, q));
    }

    std::printf("\nFlips de aresta\n");
    {
        Degradation d;
        d.flips = 0.2;
        const PatchMesh m = makeDegradedMesh(plane, 3, d);
        const auto q = vertexQuality(m.mesh);
        bool samePositions = m.mesh.vertices() == regular.mesh.vertices();
        check(samePositions, "vertices nao se movem", samePositions);
        check(m.flipped > 0, "flips realizados", m.flipped);
        check(meanValenceDeviation(m.mesh, q) > 0.5, "valencia muda", meanValenceDeviation(m.mesh, q));
        check(eulerCharacteristic(m.mesh) == 1, "chi continua 1", eulerCharacteristic(m.mesh));
        check(m.mesh.faceCount() == regular.mesh.faceCount(), "mesmo numero de faces", m.mesh.faceCount());
    }

    std::printf("\nVertices sobre a superficie (terreno)\n");
    {
        const PatchModel terrain = makeTerrain(8);
        Degradation d;
        d.anisotropy = 2.0;
        d.sizeRatio = 4.0;
        d.jitter = 0.3;
        d.flips = 0.1;
        const PatchMesh m = makeDegradedMesh(terrain, 3, d);
        check(distanceToSurface(terrain, m) < 1e-12, "todas as degradacoes menos ruido: sobre Phi", distanceToSurface(terrain, m));

        d.noise = 0.05;
        const PatchMesh noisy = makeDegradedMesh(terrain, 3, d);
        check(distanceToSurface(terrain, noisy) > 1e-4, "com ruido: fora de Phi", distanceToSurface(terrain, noisy));
    }

    std::printf("\nReprodutibilidade\n");
    {
        Degradation d;
        d.jitter = 0.3;
        d.flips = 0.2;
        d.noise = 0.02;
        d.seed = 7;
        const PatchMesh a = makeDegradedMesh(makeTeachingPatch(), 3, d);
        const PatchMesh b = makeDegradedMesh(makeTeachingPatch(), 3, d);
        const bool same = a.mesh.vertices() == b.mesh.vertices() && a.mesh.faces() == b.mesh.faces();
        check(same, "mesma semente, mesma malha", same);
    }

    std::printf("\n%s (%d falha(s))\n", failures == 0 ? "TUDO OK" : "HA FALHAS", failures);
    return failures == 0 ? 0 : 1;
}
