# Dissertação: Estimativa Robusta de Curvatura Discreta

**Estimativa Robusta de Curvatura Discreta em Malhas Triangulares Irregulares: Uma Abordagem Experimental e Adaptativa**

Período: nov/2026 a fev/2028. Cronograma, hipóteses e critérios de aceitação de cada etapa estão em
[docs/roadmap.md](docs/roadmap.md). A proposta original está em [docs/proposta_inicial.pdf](docs/proposta_inicial.pdf).

## Estrutura

```
project/
├── curvature/        biblioteca (C++, sem interface gráfica)
│   ├── surfaces      superfícies de teste com curvatura exata, geração e perturbação de malhas
│   ├── mesh_utils    ângulos, áreas de Voronoi mistas, normais, borda, característica de Euler
│   ├── estimators    estimadores de curvatura (déficit angular, Laplaciano cotangente, ...)
│   ├── patches       patches de Bézier e Hermite (Sombra 2016) e curvatura de Dill
│   ├── degradations  malhas com degradação controlada sobre os patches (etapa 2)
│   ├── quality       indicadores de qualidade local por vértice (etapa 4, hipótese H1)
│   └── metrics       erro em relação à curvatura exata
├── apps/
│   ├── benchmark     roda todos os experimentos e grava CSVs
│   ├── viewer        visualizador interativo (mapa de cores de curvatura, erro, qualidade)
│   └── degradation_viewer  mostra cada degradação e os indicadores sobre os patches
├── tests/            validação dos estimadores e das malhas degradadas
├── analysis/         scripts Python que geram os gráficos a partir dos CSVs
├── docs/             roadmap, proposta, referencias.bib
│   ├── notas/        suas anotações e fichamentos (versionados)
│   └── estudos/      PDFs de artigos, livros e slides (só locais, fora do git)
├── thesis/           texto da dissertação (LaTeX), um arquivo por capítulo
└── results/          saída do benchmark (não versionada: é sempre regenerável)
```

## Como usar

Na raiz do repositório:

```bash
python build.py build                       # compila tudo (BUILD_PROJECT=ON por padrão)
ctest --test-dir build -R curvature --output-on-failure

./build/project/dissertacao_viewer           # explorar interativamente
./build/project/dissertacao_degradacao       # ver a degradação controlada nos patches
./build/project/dissertacao_benchmark project/results --vertices
```

Gráficos (uma vez: `python -m venv .venv && .venv/bin/pip install -r project/analysis/requirements.txt`):

```bash
.venv/bin/python project/analysis/convergence.py      project/results
.venv/bin/python project/analysis/robustness.py       project/results
.venv/bin/python project/analysis/quality_vs_error.py project/results
```

As figuras vão para `project/results/figuras/`, de onde o LaTeX as lê.

## Convenções

- Precisão `double` em todo o cálculo (`geometry::Mesh3d`); `float` só para desenhar.
- Normal para fora (superfícies fechadas) ou para cima (sela); **H > 0 na esfera**.
- Estimadores recebem **só a malha**, nunca a superfície analítica (requisito da proposta adaptativa).
- Vértices de borda não têm curvatura definida: valor `NaN`, excluídos das métricas.
- Experimentos são determinísticos: mesma semente, mesmas malhas.

## Adicionando um estimador

1. Escreva a função em `curvature/estimators.cpp` (assinatura `std::vector<double>(const Mesh3d&)`).
2. Inclua uma linha em `allEstimators()`.
3. O benchmark passa a avaliá-lo automaticamente. Acrescente um teste em `tests/`.
