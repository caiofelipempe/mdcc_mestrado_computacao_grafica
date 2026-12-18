/**
 * @file benchmark.cpp
 * @brief Benchmark dos estimadores de curvatura sobre as superfícies analíticas.
 *
 * Para cada combinação superfície x nível x jitter x ruído x semente, gera a malha,
 * aplica cada estimador e compara com a curvatura analítica. Saídas:
 * - summary.csv: uma linha por (malha, estimador) com erro, valores inválidos e tempo;
 * - vertices.csv (opcional): uma linha por vértice interior no nível VertexLevel,
 *   com valor estimado, valor exato e indicadores de qualidade local.
 *
 * Os resultados são determinísticos para as mesmas sementes.
 */

#include "app.hpp"

#include "estimators.hpp"
#include "mesh_utils.hpp"
#include "metrics.hpp"
#include "quality.hpp"
#include "surfaces.hpp"

#include <imgui.h>

#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <string>
#include <thread>
#include <vector>

using namespace curvature;

namespace
{
    const int Levels[] = {1, 2, 3, 4, 5};                ///< Níveis de refinamento.
    const double JitterAmounts[] = {0.0, 0.1, 0.2, 0.3}; ///< Jitter tangencial, em frações de h.
    const double NoiseAmounts[] = {0.0, 0.02, 0.05};     ///< Ruído normal, em frações de h.
    const std::uint32_t Seeds[] = {1};                   ///< Sementes das perturbações.
    const int VertexLevel = 3;                           ///< Nível gravado em vertices.csv.

    constexpr int MeshCount = std::size(AllSurfaces) * std::size(Levels) * std::size(Seeds) *
                              std::size(JitterAmounts) * std::size(NoiseAmounts);

    /** @brief Uma linha de summary.csv. */
    struct Row
    {
        SurfaceKind surface;
        int level;
        double jitter, noise;
        std::size_t vertices;
        const Estimator *estimator;
        ErrorStats error;
        double ms;
    };

    /**
     * @brief Executa o benchmark completo e grava os CSVs em @p outDir.
     * @param done Contador de malhas processadas, lido por outra thread para mostrar o progresso.
     * @return Linhas de summary.csv.
     */
    std::vector<Row> runBenchmark(const std::filesystem::path &outDir, bool writeVertices, std::atomic<int> &done)
    {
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

        std::vector<Row> rows;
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
                                rows.push_back({kind, level, jitter, noise, mesh.vertexCount(), &est, e, ms});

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

                                        // variacao_tamanho = A_max / A_min das faces incidentes
                                        const VertexQuality &q = quality[i];
                                        std::snprintf(line, sizeof(line),
                                                      "%s,%d,%u,%g,%g,%s,%zu,%.6g,%.6g,%.6g,%.4f,%.4f,%.4f,%d\n",
                                                      surfaceName(kind), level, seed, jitter, noise, est.name, i,
                                                      exact[i], estimated[i], std::abs(estimated[i] - exact[i]),
                                                      q.minAngle, q.maxAngle, q.areaVariation, q.valence);
                                        vertices << line;
                                    }
                            }

                            ++done;
                        }

        return rows;
    }

} // namespace

int runBenchmarkCommandLine(const std::filesystem::path &outDir, bool writeVertices)
{
    std::atomic<int> done = 0;
    std::thread worker([&] { runBenchmark(outDir, writeVertices, done); });

    while (done < MeshCount)
    {
        std::printf("\r%d de %d malhas processadas   ", done.load(), MeshCount);
        std::fflush(stdout);
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
    worker.join();

    std::printf("\rResultados em %s\n", std::filesystem::absolute(outDir).string().c_str());
    return 0;
}

/** @brief App que executa runBenchmark() numa thread e mostra a tabela de RMSE por nível. */
class BenchmarkApp : public App
{
public:
    ~BenchmarkApp() override
    {
        if (m_worker.joinable())
            m_worker.join();
    }

    const char *name() const override { return "Benchmark"; }
    bool hasScene() const override { return false; }

    void ui() override
    {
        ImGui::SetNextWindowPos({10, 30}, ImGuiCond_Appearing); // abaixo do menu, ao abrir o app
        ImGui::SetNextWindowSize({620, 560}, ImGuiCond_FirstUseEver);
        ImGui::Begin("Benchmark");

        // A thread terminou: junta e pega os resultados
        if (m_worker.joinable() && m_finished)
        {
            m_worker.join();
            m_rows = std::move(m_newRows);
            m_seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - m_start).count();
        }
        const bool running = m_worker.joinable();

        ImGui::SeparatorText("Execucao");
        ImGui::TextWrapped("%d malhas: %zu superficies x %zu niveis x %zu jitters x %zu ruidos, "
                           "com todos os estimadores.",
                           MeshCount, std::size(AllSurfaces), std::size(Levels), std::size(JitterAmounts),
                           std::size(NoiseAmounts));

        ImGui::BeginDisabled(running);
        ImGui::InputText("Pasta de saida", m_outDir, sizeof(m_outDir));
        ImGui::Checkbox("Gravar vertices.csv (erro x qualidade por vertice)", &m_writeVertices);
        if (ImGui::Button("Rodar benchmark"))
            start();
        ImGui::EndDisabled();

        if (running)
        {
            const float fraction = static_cast<float>(m_done) / MeshCount;
            ImGui::ProgressBar(fraction, {-1.0f, 0.0f});
        }
        else if (!m_rows.empty())
            ImGui::Text("Pronto em %.1f s. CSVs em %s", m_seconds,
                        std::filesystem::absolute(m_outDir).string().c_str());

        if (!m_rows.empty())
            resultsTable();

        ImGui::End();
    }

private:
    void start()
    {
        m_done = 0;
        m_finished = false;
        m_start = std::chrono::steady_clock::now();

        const std::filesystem::path outDir = m_outDir;
        const bool writeVertices = m_writeVertices;
        m_worker = std::thread([this, outDir, writeVertices]
        {
            m_newRows = runBenchmark(outDir, writeVertices, m_done);
            m_finished = true;
        });
    }

    /** @brief Tabela de RMSE por nível e estimador para a superfície e a perturbação escolhidas. */
    void resultsTable()
    {
        ImGui::SeparatorText("Resultados");

        const char *surfaces[] = {surfaceName(SurfaceKind::Sphere), surfaceName(SurfaceKind::Torus),
                                  surfaceName(SurfaceKind::Saddle), surfaceName(SurfaceKind::Ellipsoid)};
        ImGui::Combo("Superficie", &m_surface, surfaces, 4);

        auto valueCombo = [](const char *label, int &index, const double *values, int count)
        {
            std::string preview = std::to_string(values[index]).substr(0, 4);
            if (ImGui::BeginCombo(label, preview.c_str()))
            {
                for (int i = 0; i < count; ++i)
                {
                    const std::string text = std::to_string(values[i]).substr(0, 4);
                    if (ImGui::Selectable(text.c_str(), i == index))
                        index = i;
                }
                ImGui::EndCombo();
            }
        };
        valueCombo("Jitter (x h)", m_jitter, JitterAmounts, static_cast<int>(std::size(JitterAmounts)));
        valueCombo("Ruido (x h)", m_noise, NoiseAmounts, static_cast<int>(std::size(NoiseAmounts)));

        if (ImGui::BeginTable("resultados", 6, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg))
        {
            ImGui::TableSetupColumn("Nivel");
            ImGui::TableSetupColumn("Vertices");
            ImGui::TableSetupColumn("Estimador");
            ImGui::TableSetupColumn("RMSE");
            ImGui::TableSetupColumn("Erro max");
            ImGui::TableSetupColumn("Invalidos");
            ImGui::TableHeadersRow();

            for (const Row &r : m_rows)
            {
                if (r.surface != AllSurfaces[m_surface] || r.jitter != JitterAmounts[m_jitter] ||
                    r.noise != NoiseAmounts[m_noise])
                    continue;

                ImGui::TableNextRow();
                ImGui::TableNextColumn();
                ImGui::Text("%d", r.level);
                ImGui::TableNextColumn();
                ImGui::Text("%zu", r.vertices);
                ImGui::TableNextColumn();
                ImGui::TextUnformatted(r.estimator->name);
                ImGui::TableNextColumn();
                ImGui::Text("%.3g", r.error.rmse);
                ImGui::TableNextColumn();
                ImGui::Text("%.3g", r.error.maxAbs);
                ImGui::TableNextColumn();
                ImGui::Text("%d", r.error.invalid);
            }
            ImGui::EndTable();
        }
        ImGui::TextDisabled("Graficos: scripts em project/analysis (leem os CSVs).");
    }

    char m_outDir[256] = "project/results";
    bool m_writeVertices = false;
    std::thread m_worker;
    std::atomic<int> m_done = 0;
    std::atomic<bool> m_finished = false;
    std::vector<Row> m_newRows; ///< Escrito pela thread de trabalho; lido só depois de m_finished.
    std::chrono::steady_clock::time_point m_start;
    double m_seconds = 0.0;

    std::vector<Row> m_rows; ///< Resultados exibidos.
    int m_surface = 0, m_jitter = 0, m_noise = 0;
};

std::unique_ptr<App> makeBenchmarkApp()
{
    return std::make_unique<BenchmarkApp>();
}
