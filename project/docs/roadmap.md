# Roadmap da dissertação

**Tema:** Estimativa Robusta de Curvatura Discreta em Malhas Triangulares Irregulares: Uma Abordagem Experimental e Adaptativa
(*Robust Discrete Curvature Estimation on Irregular Triangle Meshes: An Experimental and Adaptive Approach*)

**Período:** 16/11/2026 a 28/02/2028 (proposta completa em [proposta_inicial.pdf](proposta_inicial.pdf))

**Questão central:** é possível melhorar a estabilidade e a precisão da estimativa de curvatura discreta em malhas
triangulares irregulares por meio de uma estratégia adaptativa que considere a qualidade local da malha?

## Hipóteses

| | Hipótese | Como testar |
|---|---|---|
| H1 | A qualidade local da triangulação está associada ao erro dos estimadores clássicos. | Correlação entre indicadores por vértice (ângulo mínimo, variação de tamanho) e erro, a partir do `vertices.csv` do benchmark. |
| H2 | Uma estratégia adaptativa reduz o erro em malhas irregulares em comparação com estimadores fixos. | Comparar RMSE/erro máximo do adaptativo contra cada baseline, nas mesmas malhas e sementes. |
| H3 | A melhoria de robustez vem com custo computacional aceitável. | Coluna `tempo_ms` do benchmark; razão de custo adaptativo / baseline. |

**Restrição importante:** a estratégia adaptativa não pode usar a curvatura analítica. Ela só pode olhar para a malha.

## Marcos e critérios de aceitação

Cada etapa só é considerada concluída quando todos os critérios estão cumpridos.

### E1. Fundamentação (nov/2026 a jan/2027)
- [ ] Ler Crane (DDG, cap. de curvatura) e Meyer et al. (2003); fichamentos em `docs/notas/`.
- [ ] Revisão inicial com 12 a 15 trabalhos, registrados em `docs/referencias.bib`.
- [ ] Deduzir à mão o déficit angular, a área de Voronoi mista e o Laplaciano cotangente.
- [ ] Rascunho do capítulo de fundamentação (`thesis/capitulos/02_fundamentacao.tex`).

**Critério:** fórmulas deduzidas e notas revisadas pelo orientador.

### E2. Estimadores de referência (fev a abr/2027)
- [x] Déficit angular (K) e Laplaciano cotangente (H). Ver `curvature/estimators.cpp`.
- [x] Estimadores por ajuste local: quádrica no 2-anel (K e H) e tensor de curvatura de Rusinkiewicz (K e H);
  H também pelo ângulo diedral.
- [x] Superfícies analíticas: esfera, toro, sela e elipsoide (`curvature/surfaces.cpp`).

**Critério:** os testes (`ctest`) passam; o Gauss–Bonnet discreto fecha em 2πχ; o erro na esfera regular cai com o refinamento.

### E3. Protocolo experimental (mai a jul/2027): **marco decisivo**
- [x] Perturbações reprodutíveis (com semente): deslocamento tangencial e ruído normal.
- [x] Patches paramétricos de Sombra (Bézier e Hermite) com curvatura de Dill (`curvature/patches.cpp`).
- [x] Degradação controlada nos patches: anisotropia (agulhas/tampas), variação de tamanho, jitter, flips e
  ruído (`curvature/degradations.cpp`), com os indicadores da etapa 4 (`curvature/quality.cpp`).
- [ ] Degradações nas superfícies analíticas do benchmark; amostragem aleatória; malhas do gerador de Sombra
  (quadtree com transições); malhas reais.
- [ ] Gráficos de convergência e de qualidade x erro (`analysis/`).

**Critério (jul/2027):** benchmark completo rodando e resultados quantitativos confiáveis. Se não estiver pronto,
priorizar isto sobre qualquer outra coisa.

### E4. Estratégia adaptativa (ago a out/2027)
- [ ] Escolher a regra: selecionar estimador, ajustar vizinhança ou combinar estimativas.
- [ ] Definir a contribuição exata até **30/09/2027**.

**Critério:** ganho mensurável (H2) em pelo menos uma classe de malhas irregulares.
**Plano B (out/2027):** se não houver potencial, a dissertação passa a ser experimental: análise de condições de falha e
recomendações de escolha de estimador.

### E5. Avaliação e redação (nov a dez/2027)
- [ ] Comparação final com os baselines e ablações.
- [ ] Capítulos de metodologia e resultados.

### E6. Conclusão e defesa (jan a fev/2028)
- [ ] Versão para a banca em jan/2028.
- [ ] Defesa até 28/02/2028.

## Métricas

| Critério | Como medir | Onde |
|---|---|---|
| Precisão | Erro absoluto médio e RMSE em relação à curvatura analítica | `summary.csv` |
| Robustez | Variação do erro ao aumentar a perturbação | `summary.csv`, colunas `jitter` e `ruido` |
| Convergência | Erro x tamanho médio da aresta `h` (log-log) | `analysis/convergence.py` |
| Custo | Tempo de execução | coluna `tempo_ms` |
| Estabilidade | Valores inválidos (NaN/inf) | coluna `invalidos` |
| Preservação geométrica | Gauss–Bonnet (soma de K·A = 2πχ) e sinais | `tests/` |

A ausência de convergência pontual (ex.: H com cotangentes em malhas irregulares) **não** indica erro de
implementação: é um resultado conhecido. Comparar sempre com o erro integrado.
