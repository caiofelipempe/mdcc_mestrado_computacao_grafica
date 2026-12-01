# Roteiro da apresentação — Estado da Arte: Estimativa de Curvatura Discreta

**Duração estimada:** 25 a 30 minutos (29 slides; os de seção e encerramento são rápidos).
**Dica:** os números entre colchetes são o tempo aproximado de cada slide.

---

## Slide 1 — Título [0:30]

Bom dia. Vou apresentar o estado da arte sobre estimativa de curvatura discreta em malhas triangulares, que é o tema da minha dissertação de mestrado. Avaliei oito trabalhos, olhando para três coisas em cada um: o Qualis do veículo, o que o trabalho faz e quais são as conclusões.

---

## Slide 2 — O roteiro da dissertação [1:30]

Antes dos trabalhos, o contexto. A questão central da dissertação é esta: dá para melhorar a estabilidade e a precisão da curvatura estimada em malhas irregulares usando uma estratégia adaptativa, que leve em conta a qualidade local da malha?

Isso se desdobra em três hipóteses. H1: a qualidade dos triângulos está ligada ao erro dos estimadores clássicos. H2: uma estratégia adaptativa erra menos do que um estimador fixo em malhas irregulares. H3: essa melhoria tem um custo computacional aceitável.

O período vai de novembro de 2026 a fevereiro de 2028, e o marco mais importante é ter um benchmark funcionando até julho de 2027.

---

## Slide 3 — Trabalhos avaliados e critérios [1:00]

Estes são os oito trabalhos, em ordem cronológica: de Meyer e colegas, de 2003, até o tutorial de Wagner, Bunge e Botsch, de 2026.

Para cada um, avaliei o Qualis do veículo, o que o trabalho faz e as conclusões que os próprios autores tiram, incluindo as limitações que eles reconhecem.

---

## Slide 4 — Visão geral dos trabalhos avaliados [1:00]

Aqui está o resumo de tipo, veículo e Qualis. Só três trabalhos têm estrato: Lenz e colegas no SIBGRAPI, A3; Wagner e Botsch no VMV, B3; e Siqueira e colegas no IMR, que aparece como B1 numa classificação anterior, mas não consta da lista de Computação 2017–2020.

Os outros são capítulo de livro, notas de curso, tutorial ou dissertação, e esses tipos não recebem Qualis. Vale lembrar que o Qualis avalia o veículo, não o trabalho em si.

---

## Slide 5 — Qualis: como os veículos são classificados [0:45]

Rapidamente, como funciona. Na Computação, os eventos são classificados pelo índice h5, que vem do Google Scholar Metrics. A1 a partir de 35, A2 a partir de 25, e assim por diante até B4. Notas de curso, capítulos de livro, tutoriais e dissertações ficam de fora. E os trabalhos anteriores a 2017 aparecem com o estrato atual do veículo, que indica o prestígio do veículo hoje.

---

## Slide 6 — Como os trabalhos se encaixam [1:00]

Os trabalhos formam uma sequência. Crane dá os fundamentos. Meyer e colegas definem os estimadores clássicos: o defeito angular para a curvatura gaussiana e o Laplaciano cotangente para a média. Wagner e Botsch mostram que esses operadores falham em malhas degeneradas. O tutorial de 2026 ensina a implementar versões robustas.

E há uma aplicação: Sousa, Lenz, Siqueira, Sombra e Oliveira usam esses estimadores para decidir onde refinar malhas, mas nenhum deles avalia se a curvatura estimada está correta. É esse ponto que liga a dissertação a essa linha.

---

## Slide 7 — Seção: Trabalhos avaliados [0:10]

Vamos aos trabalhos, um por um.

---

## Slide 8 — 1. Meyer, Desbrun, Schröder & Barr (2003) [1:00]

O primeiro é o trabalho clássico de Meyer, Desbrun, Schröder e Barr, publicado no livro *Visualization and Mathematics III*, da Springer. Por ser capítulo de livro, não tem Qualis.

Eles propõem um conjunto unificado de operadores para calcular normal, curvatura média, curvatura gaussiana e curvaturas principais em qualquer malha triangular. A ideia é tratar essas quantidades como médias sobre uma região em volta do vértice, usando células de Voronoi e um método misto de elementos e volumes finitos. A área usada é a chamada área mista: a área de Voronoi com uma correção para triângulos obtusos.

---

## Slide 9 — 1. Meyer et al. — os estimadores clássicos [1:00]

Estas são as três fórmulas. A curvatura média sai do Laplaciano cotangente: a soma, nos vizinhos, de cotangente de alfa mais cotangente de beta vezes a diferença de posições, dividida pela área, resulta em duas vezes H vezes a normal. A curvatura gaussiana é o defeito angular: dois pi menos a soma dos ângulos em volta do vértice, dividido pela área. E as curvaturas principais saem das duas anteriores.

São exatamente as fórmulas que aparecem no roteiro da dissertação, e serão os baselines.

---

## Slide 10 — 1. Meyer et al. — conclusões e limitações [1:00]

Os autores concluem que os operadores ficam próximos do caso contínuo e que as estimativas são ótimas em precisão sob condições brandas de suavidade.

O ponto de atenção é justamente esse "sob condições de suavidade". O artigo não estuda malhas irregulares ou degeneradas. O peso cotangente fica negativo com ângulos obtusos e indefinido com ângulos perto de zero, e a área mista degenera junto com o triângulo.

---

## Slide 11 — 2. Sousa (2004) [1:00]

O segundo é a dissertação de Sousa, de 2004, no MDCC da UFC, com orientação do professor Bento e coorientação do professor Creto. Sem Qualis.

Ele gera malhas adaptativas comparando, em cada vértice, a curvatura analítica do modelo com a curvatura discreta da malha, calculada pelos operadores de Meyer. O erro relativo entre as duas diz onde refinar.

O erro cai a cada passo: numa bolha, de 98% para 24%; numa sela, de 87% para 28%. E o próprio autor reconhece uma limitação que interessa muito aqui: a precisão dos operadores discretos não foi avaliada.

---

## Slide 12 — 3. Lenz, Cavalcante-Neto & Vidal (SIBGRAPI 2009) [1:00]

O terceiro foi publicado no SIBGRAPI 2009, Qualis A3, e tem uma versão estendida na dissertação de Cesar, também da UFC.

Ele refina malhas já existentes na GPU, interpolando superfícies cúbicas, os PN triangles, sobre as faces, para suavizar silhuetas. Cada vértice recebe um nível de refinamento, e a curvatura gaussiana discreta é um dos critérios para esse nível.

O ganho chega a 3479% sobre o método anterior, sem fissuras entre triângulos, e o método funciona com malhas existentes.

---

## Slide 13 — 4. Oliveira (2013) [0:45]

O quarto é a dissertação de Oliveira, de 2013, orientada pelo professor Creto. Ela simula tecidos com uma malha triangular e um modelo massa-mola-amortecedor, detectando colisões. A malha é refinada ou simplificada durante a animação, considerando compressão, colisões e a curvatura das molas.

O interessante para o tema é que a curvatura é calculada numa malha que se deforma e fica irregular a cada passo. Mas o trabalho não estuda a estimativa em si.

---

## Slide 14 — 5. Siqueira et al. (2013) e Sombra (2016) [1:15]

O quinto agrupa dois trabalhos da mesma linha. Siqueira e colegas, no IMR de 2013, levam o critério de Sousa para superfícies paramétricas quaisquer, com um critério de parada por tolerância. Sombra, na dissertação de 2016, paraleliza o método com MPI.

Os dois calculam a curvatura discreta pelo defeito angular. Nos testes de Sombra, o erro global chega a 0,12–0,26% em cerca de quatro passos, com terrenos de 1,5 a 1,8 milhão de elementos, e o tempo cai 82–84% com oito processos. A limitação é que o tamanho dos elementos é ajustado por um fator empírico.

---

## Slide 15 — 6. Crane — DDG: An Applied Introduction (2025) [0:45]

O sexto são as notas de curso de Keenan Crane, da Carnegie Mellon, atualizadas em 2025 e gratuitas. Não têm Qualis. É o material-base do roteiro para os três primeiros meses. Ensina geometria diferencial de superfícies junto com processamento de geometria, e passa por superfícies combinatórias, cálculo exterior, curvatura discreta, Laplaciano, parametrização e campos vetoriais.

---

## Slide 16 — 6. Crane — curvatura de superfícies discretas [1:00]

No capítulo de curvatura, Crane deriva a curvatura média a partir do gradiente da área, que dá a fórmula cotangente, e mostra que o gradiente do volume dá uma normal diferente. A curvatura gaussiana aparece como o defeito angular, que é uma área na esfera unitária, e somando os defeitos sai o teorema de Gauss–Bonnet discreto.

A mensagem central é que a mesma curvatura contínua admite várias definições discretas, cada uma preservando propriedades diferentes. Isso justifica comparar estimadores, em vez de procurar o "certo".

---

## Slide 17 — 6. Crane — testes numéricos e conclusões [0:45]

A seção 5.6 propõe exercícios: comparar o defeito angular com um ajuste quadrático, medir erros na esfera unitária em malhas irregulares e semirregulares, e fazer gráficos log-log de convergência. Ela não traz resultados; as perguntas ficam para o aluno. Na prática, é uma versão pequena do experimento da dissertação.

---

## Slide 18 — 7. Wagner & Botsch (VMV 2025) [1:00]

O sétimo é o trabalho mais recente com Qualis: Wagner e Botsch, no VMV 2025, estrato B3.

A motivação é que muitos algoritmos resolvem equações diferenciais em malhas, e a precisão depende da qualidade da malha. Malhas de Marching Cubes ou de grandes bases de dados têm elementos degenerados, e aí o Laplaciano cotangente gera NaN ou erros grandes. As contribuições são uma avaliação extensa das bibliotecas e uma extensão do método TFEM.

---

## Slide 19 — 7. Wagner & Botsch — protocolo experimental [1:00]

Eles avaliam implementações trigonométricas, intrínsecas, extrínsecas e não padrão, em bibliotecas como Geogram, OpenMesh, libigl, PMP e CGAL. As malhas de teste incluem casos sintéticos com "agulhas", que são triângulos longos e finos, e "capas", com um ângulo perto de 180 graus, com nível de degeneração controlável, além de malhas reais do Thingi10k.

Medem o erro relativo, a porcentagem de NaN e a porcentagem de falha. Esse protocolo é um bom modelo para o benchmark da dissertação.

---

## Slide 20 — 7. Wagner & Botsch — resultados [1:00]

Os números chamam atenção. As implementações trigonométricas dão cerca de 91% de NaN nos testes de Poisson. A libigl, cerca de 63%. As extrínsecas, entre 5% e 11%. E cerca de 10% dos modelos do Thingi10k nem geram uma matriz válida com os Laplacianos comuns.

A solução deles, o D-TFEM, limita o determinante do Jacobiano por uma constante local, baseada no tamanho médio das arestas, o que a torna invariante à escala.

---

## Slide 21 — 7. Wagner & Botsch — conclusões e limitações [1:00]

As conclusões: evitar cotangente por trigonometria, não truncar pesos negativos e ignorar triângulos de área quase zero. Os métodos não padrão melhoram muito a robustez, ao custo de violar um pouco a precisão linear, e o D-TFEM é um substituto direto com custo desprezível. Ele ainda falha quando todos os triângulos em volta de um vértice têm área zero.

E uma observação importante: o artigo não estuda estimativa de curvatura. A curvatura média só aparece como teste, e a gaussiana não é discutida.

---

## Slide 22 — 8. Wagner, Bunge & Botsch (Eurographics 2026) [0:45]

O último é o tutorial do Eurographics 2026. Sem Qualis, por ser tutorial. Mostra como implementar gradiente, divergência e Laplaciano robustos, em malhas de triângulos e de polígonos. As recomendações seguem o artigo de 2025: evitar trigonometria, usar D-TFEM em elementos degenerados. Também não trata curvatura em profundidade, mas é um bom guia prático para implementar os baselines.

---

## Slide 23 — Seção: Síntese [0:10]

Agora, a síntese.

---

## Slide 24 — Comparação dos trabalhos [1:00]

Esta tabela coloca os oito lado a lado. Dá para ver três grupos. Meyer e Crane tratam diretamente das duas curvaturas. Sousa, Lenz e Siqueira/Sombra usam a curvatura como critério de refinamento, sem avaliá-la. E Wagner e Botsch tratam de malhas ruins, mas pelo Laplaciano, não pela curvatura.

Nenhum dos oito avalia a precisão dos estimadores de curvatura em malhas irregulares.

---

## Slide 25 — O que os trabalhos estabelecem [1:00]

Juntando tudo: existem várias definições discretas da mesma curvatura; o defeito angular e o Laplaciano cotangente são os estimadores clássicos e são ótimos sob suavidade; o Laplaciano falha em malhas degeneradas, e há correções baratas; a comparação de estimadores em malhas irregulares é um experimento bem definido; e a geração adaptativa por curvatura depende desses estimadores sem avaliar sua precisão.

---

## Slide 26 — Lacunas identificadas [1:15]

Ficam cinco lacunas.

Primeira: os trabalhos de robustez tratam do Laplaciano; ninguém estuda o defeito angular em malhas irregulares.

Segunda: o cronograma pede um estimador por ajuste local, e nenhuma das referências descreve um.

Terceira: o roteiro pede separar erro pontual de erro integrado, mas a bibliografia não traz a teoria por trás dessa diferença.

Quarta: nenhum trabalho usa a qualidade local da malha para escolher ou combinar estimadores. Esse é o espaço da contribuição original.

Quinta: o defeito angular, usado por Sousa, Siqueira e Sombra no refinamento adaptativo, é justamente o menos estudado quanto à robustez.

---

## Slide 27 — Ligação com o cronograma do roteiro [1:00]

E como isso se encaixa no cronograma: de novembro a janeiro, fundamentação com Crane; de fevereiro a abril, os baselines de Meyer, com as versões robustas do tutorial; de maio a julho, o protocolo experimental inspirado em Wagner e Botsch; de agosto a outubro, a proposta adaptativa, que é a lacuna; e no fim, a comparação. Como aplicação opcional, dá para testar o melhor estimador no critério de refinamento de Sousa, Siqueira e Sombra.

---

## Slide 28 — Referências [0:10]

Aqui estão as referências completas, em ordem cronológica.

---

## Slide 29 — Obrigado [0:30]

Para concluir: os trabalhos cobrem os fundamentos, os estimadores clássicos e a robustez do Laplaciano, e mostram que a geração adaptativa de malhas depende desses estimadores sem avaliar sua precisão. O que falta, e é onde a dissertação entra, é a robustez da curvatura gaussiana, o ajuste local e a seleção adaptativa.

Obrigado. Fico à disposição para perguntas.

---

## Perguntas prováveis

- **Por que só oito trabalhos?** São as quatro referências do roteiro do orientador mais os trabalhos da linha de geração adaptativa por curvatura. O roteiro prevê ampliar a revisão para 12 a 15 trabalhos.
- **Por que tantos trabalhos sem Qualis?** Notas de curso, tutoriais, capítulos de livro e dissertações não são classificados. Mesmo assim, são a base técnica do tema: Meyer et al. é a referência clássica dos estimadores.
- **Qual o estimador por ajuste local que vai usar?** Ainda a definir. O roteiro exige pelo menos um, e essa é uma das lacunas da bibliografia atual.
- **Como evitar que a seleção adaptativa use a curvatura de referência?** A regra deve usar só indicadores calculáveis da malha (ângulo mínimo, razão de aspecto, variação de tamanho), nunca a curvatura analítica, que não existe em malhas reais.
