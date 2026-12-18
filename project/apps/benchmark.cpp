// Benchmark dos estimadores de curvatura.
//
// Para cada superfície x nível de refinamento x perturbação x estimador, gera a
// malha, estima a curvatura e compara com o valor exato.
//
// Uso:  dissertacao_benchmark [pasta_saida] [--vertices]
//   summary.csv   uma linha por execução (precisão, estabilidade, custo)
//   vertices.csv  (com --vertices) uma linha por vértice, só no nível VertexLevel:
//                 erro x qualidade local (H1)
//
// Tudo é determinístico: a mesma semente gera exatamente as mesmas malhas.

#include "estimators.hpp"
#include "mesh_utils.hpp"
#include "metrics.hpp"
#include "quality.hpp"
#include "surfaces.hpp"

#include <chrono>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>

using namespace curvature;

// ── Configuração do experimento ─────────────────────────────────────────────
const int Levels[] = {1, 2, 3, 4, 5};
const double JitterAmounts[] = {0.0, 0.1, 0.2, 0.3}; // fração de h (tangencial)
const double NoiseAmounts[] = {0.0, 0.02, 0.05};     // fração de h (normal)
const std::uint32_t Seeds[] = {1};                   // aumente para ter barras de erro
const int VertexLevel = 3;                           // nível salvo em vertices.csv

int main(int argc, char **argv)
{
    std::filesystem::path outDir = "results";
    bool writeVertices = false;

    for (int i = 1; i < argc; ++i)
    {
        const std::string arg = argv[i];
        if (arg == "--vertices")
            writeVertices = true;
        else
            outDir = arg;
    }

    std::filesystem::create_directories(outDir);

    std::ofstream summary(outDir / "summary.csv");
    summary << "superficie,nivel,semente,jitter,ruido,vertices,h,grandeza,estimador,"
               "n,invalidos,erro_medio,rmse,erro_max,tempo_ms\n";

    std::ofstream vertices;
    if (writeVertices)
    {
        vertices.open(outDir / "vertices.csv");
        vertices << "superficie,nivel,semente,jitter,ruido,estimador,vertice,"
                    "exato,estimado,erro,angulo_min,angulo_max,variacao_tamanho,valencia\n";
    }

    int runs = 0;
    for (SurfaceKind kind : AllSurfaces)
        for (int level : Levels)
            for (std::uint32_t seed : Seeds)
                for (double jitter : JitterAmounts)
                    for (double noise : NoiseAmounts)
                    {
                        Surface surface;
                        surface.kind = kind;

                        Mesh3d mesh = makeMesh(surface, level);
                        jitterTangential(mesh, surface, jitter, seed);
                        addNormalNoise(mesh, surface, noise, seed + 1000);

                        const double h = meanEdgeLength(mesh);
                        const auto boundary = boundaryVertices(mesh);
                        const auto quality = writeVertices ? vertexQuality(mesh) : std::vector<VertexQuality>{};

                        for (const Estimator &est : allEstimators())
                        {
                            const auto start = std::chrono::steady_clock::now();
                            const auto estimated = est.compute(mesh);
                            const double ms = std::chrono::duration<double, std::milli>(
                                                  std::chrono::steady_clock::now() - start)
                                                  .count();

                            const auto exact = exactValues(surface, mesh, est.quantity);
                            const ErrorStats e = computeErrors(estimated, exact, boundary);

                            char line[512];
                            std::snprintf(line, sizeof(line),
                                          "%s,%d,%u,%g,%g,%zu,%.6g,%s,%s,%d,%d,%.6g,%.6g,%.6g,%.4f\n",
                                          surfaceName(kind), level, seed, jitter, noise, mesh.vertexCount(), h,
                                          quantityName(est.quantity), est.name,
                                          e.count, e.invalid, e.meanAbs, e.rmse, e.maxAbs, ms);
                            summary << line;

                            if (writeVertices && level == VertexLevel)
                                for (std::size_t i = 0; i < mesh.vertexCount(); ++i)
                                {
                                    if (boundary[i])
                                        continue;

                                    const VertexQuality &q = quality[i];
                                    std::snprintf(line, sizeof(line),
                                                  "%s,%d,%u,%g,%g,%s,%zu,%.6g,%.6g,%.6g,%.4f,%.4f,%.4f,%d\n",
                                                  surfaceName(kind), level, seed, jitter, noise, est.name, i,
                                                  exact[i], estimated[i], std::abs(estimated[i] - exact[i]),
                                                  q.minAngle, q.maxAngle, q.sizeVariation, q.valence);
                                    vertices << line;
                                }
                        }

                        ++runs;
                        std::printf("\r%d malhas processadas (%s, nivel %d)   ", runs, surfaceName(kind), level);
                        std::fflush(stdout);
                    }

    std::printf("\nResultados em %s\n", std::filesystem::absolute(outDir).string().c_str());
    return 0;
}
