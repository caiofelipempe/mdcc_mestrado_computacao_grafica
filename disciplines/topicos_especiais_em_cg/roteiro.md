# Roteiro de apresentação por slide (versão final)
 
**Arquivo:** Estado da Arte - Curvatura Discreta - Final.pptx (25 slides)
**Apresentação:** Curvatura discreta na geração adaptativa de malhas: estado da arte
**Duração:** cerca de 24 minutos. Os slides de Siqueira (6–7), do Gmsh (9) e da comparação (15) levam mais tempo.
 
| Bloco | Slides | Tempo |
|---|---|---|
| Abertura e contexto | 1–3 | 2 min 15 s |
| A linha | 4–5 | 1 min 45 s |
| Os trabalhos | 6–10 | 6 min 30 s |
| Artigos citados | 11–14 | 3 min 30 s |
| Síntese | 15–17 | 3 min |
| Aproveitamento técnico | 18–20 | 3 min |
| Sugestões e fechamento | 21–25 | 4 min |
 
---
 
## Slide 1 · Capa (30 s)
 
**Fala:**
"Boa tarde. Vou apresentar o estado da arte da curvatura discreta na geração adaptativa de malhas. Começo pelo trabalho de Siqueira e coautores, do grupo CRAb aqui da UFC, e sigo para trabalhos mais recentes da mesma linha, de 2019 a 2023. O que me interessa é o estimador de curvatura que esses métodos usam."
 
**Transição:** "A apresentação está organizada assim."
 
---
 
## Slide 2 · Sumário (45 s)
 
**Fala:**
"São cinco partes. Primeiro, as fórmulas de curvatura discreta. Depois, a linha no tempo e o laço adaptativo guiado por curvatura. Em seguida, os trabalhos: Siqueira et al. e quatro trabalhos recentes, além dos artigos de curvatura que eles citam. Depois, a síntese. Por fim, o que dá para reaproveitar tecnicamente e sugestões de pesquisa."
 
**Ênfase (caixa "Foco"):** "O foco é o estimador de curvatura discreta que esses métodos usam como sensor."
 
---
 
## Slide 3 · As fórmulas clássicas do 1-anel (1 min)
 
**Fala:**
"À esquerda, a curvatura gaussiana por déficit angular: quanto falta para os ângulos em volta do vértice somarem 2π, dividido por uma área local. À direita, o Laplaciano cotangente, que dá a curvatura média."
 
**Ênfase:** "Os trabalhos não usam todos a mesma coisa. A área local pode ser a área mista de Voronoi, de Meyer, ou um terço da área das faces, de Kim, usado por Siqueira. A curvatura média pode vir de ângulos diedros ou de um tensor por face, o de Rusinkiewicz. Guardem isso, porque volta na síntese."
 
**Transição:** "Quem fez o quê, e quando."
 
---
 
## Slide 4 · Do CRAb/UFC aos trabalhos recentes, 2009–2023 (45 s)
 
**Fala:**
"Na faixa de cima, o CRAb: a dissertação de Daniel Siqueira em 2009, o SIBGRAPI 2010 e o International Meshing Roundtable de 2013. Na de baixo, os trabalhos recentes: Su et al. em 2019, na Computer-Aided Design; Beaufort et al. e Bawin et al. em 2020, do grupo do Gmsh; e Nebel e Chern em 2023."
 
**Ênfase:** "Todos adaptam a malha à curvatura. A diferença está na superfície de entrada e no estimador usado."
 
---
 
## Slide 5 · O laço adaptativo guiado por curvatura (1 min)
 
**Fala (seguindo as setas):**
"Há uma entrada, que pode ser uma superfície paramétrica ou uma malha já triangulada. Estima-se a curvatura na malha atual. A curvatura vira um critério: um erro, um campo de tamanhos ou uma métrica. Depois vem a adaptação, que refina, desrefina ou move vértices. E o laço se repete."
 
**Ênfase (caixa):** "A curvatura discreta é o sensor do laço. Se o sensor erra em triângulos ruins, o laço refina no lugar errado."
 
**Transição:** "Começo pelo trabalho do CRAb."
 
---
 
## Slide 6 · Siqueira et al. (1 min 15 s)
 
**Fala:**
"Daniel Siqueira desenvolveu esse trabalho em três etapas. A dissertação de 2009 trata de geração adaptativa com controle de curvatura. O SIBGRAPI 2010 propõe uma estratégia hierárquica com árvores. O artigo do IMR de 2013 consolida o método. Ele refina e desrefina, usa erros locais para manter a qualidade global, faz transições suaves e serve para qualquer superfície paramétrica."
 
**Nota de fonte (rodapé):** "O detalhamento do método segue a dissertação de Sombra, de 2016, que reproduz e paraleliza o processo."
 
**Só se perguntarem:** o texto completo do IMR é pago, e o PDF da dissertação de 2009 no site do MDCC está com o texto corrompido. O resumo e as referências foram conferidos na Springer.
 
**Transição:** "Como a curvatura entra nesse método?"
 
---
 
## Slide 7 · Como a curvatura entra no método de Siqueira (1 min 30 s)
 
**Fala (um cartão por vez):**
- **Analítica:** "Fórmulas de Dill, a partir das derivadas da parametrização."
- **Discreta:** "Gauss-Bonnet de Kim et al.: déficit angular dividido por um terço da área das faces. Na borda, π no lugar de 2π."
- **K ≈ 0:** "Quando a curvatura gausiana é perto de curvatura zero, o método troca para um operador de média por ângulos diedros."
- **Erro e passo:** "Erro relativo por nó, média global, e o tamanho muda por um fator empírico."
 
**Ênfase:** "O operador de Kim é usado sem comparação com alternativas. Na versão paralela de Sombra, o erro global cai de 60,1% para 0,15% em uns quatro passos."
 
**Transição:** "Agora, os trabalhos recentes."
 
---
 
## Slide 8 · Su et al. (2019) (1 min 15 s)
 
**Fala:**
"Su et al. amostram o ciclo normal, e não só a superfície. Usam uma parametrização conforme e transporte ótimo para concentrar pontos onde a curvatura gaussiana é grande, e depois triangulam com Delaunay. As medidas de curvatura são as clássicas: déficit angular para K e ângulos diedros para H."
 
**Evidência:** "A garantia, tomada de um trabalho anterior, limita o erro das medidas desde que os ângulos sejam limitados por baixo. Em alguns modelos, como Bunny e Bimba, eles têm a menor distância de curvatura entre cinco métodos."
 
**Limitações:** "Só aceitam genus zero com uma borda, o erro é medido em regiões escolhidas à mão e o método não vence em todos os modelos."
 
**Ligação:** "É o mesmo par de operadores de Siqueira, agora com uma garantia que depende da qualidade dos ângulos."
 
---
 
## Slide 9 · Gmsh (2020): Beaufort et al. e Bawin et al. (1 min 30 s)
 
**Fala (cartão da esquerda):**
"Beaufort et al. geram malhas a partir de modelos já triangulados, reparametrizando a superfície. A curvatura vem do tensor de Rusinkiewicz em cada vértice. As malhas saem adaptadas à curvatura, com até 4,9 milhões de triângulos."
 
**Fala (cartão da direita):**
"Bawin et al. transformam essa curvatura num campo de tamanhos: h = 2π dividido pela maior curvatura vezes o número de nós por raio. Avaliaram cerca de 190 malhas, com eficiência mediana acima de 0,8."
 
**Ênfase:** "A limitação é que uma malha de entrada mal resolvida gera curvaturas extremas, e não há análise de erro do estimador."
 
**Ligação (caixa):** "É a mesma ideia de Siqueira, mas sem curvatura analítica. O estimador vira a única fonte."
 
---
 
## Slide 10 · Nebel & Chern (2023) (1 min)
 
**Fala:**
"É o trabalho mais recente. Em vez de refinar, eles movem a malha sem mudar a topologia, minimizando uma energia de Dirichlet numa métrica dada pelo operador de forma. O operador de forma é estimado por triângulo, a partir das normais dos vértices, e um expoente controla a anisotropia."
 
**Limitações:** "Não há tabelas de erro nem comparação com outros métodos, e o solver pode virar ou afinar triângulos em cantos vivos."
 
**Ligação:** "Aqui a adaptação é por movimento, mas o estimador por triângulo também nunca é avaliado."
 
**Transição:** "Que estimadores estão por trás desses trabalhos?"
 
---
 
## Slide 11 · Os estimadores de curvatura por trás desses trabalhos (45 s)
 
**Fala:**
"Siqueira cita Meyer, Magid e Kim; o operador de Kim é o que ele usa. Beaufort e Bawin usam Rusinkiewicz. O IMR cita também análises de convergência, como Xu e Meek e Walton."
 
**Ênfase:** "Cada trabalho escolhe um estimador e segue com ele. Vou detalhar três: Meyer, Magid e Rusinkiewicz."
 
**Só se perguntarem:** Kim et al. (1999), Xu e Meek & Walton não foram detalhados porque o texto completo não estava acessível.
 
---
 
## Slide 12 · Meyer et al. (2003) (45 s)
 
**Fala:**
"São os operadores clássicos: curvatura média pelo Laplaciano cotangente, gaussiana pelo déficit angular, e a área mista de Voronoi, com regra para triângulos obtusos."
 
**Limitações:** "Os pesos cotangentes ficam instáveis com ângulos perto de 0 ou π, e não há convergência pontual garantida em malhas irregulares."
 
**Ligação:** "Siqueira cita o artigo, mas usa um terço da área, de Kim, no lugar da área mista."
 
---
 
## Slide 13 · Magid, Soldea & Rivlin (2007) (1 min)
 
**Fala:**
"Comparam quatro famílias de estimadores em superfícies com curvatura analítica e em dados de scanner. Em dados sintéticos, Gauss-Bonnet com um terço da área é o mais preciso para K, e o paraboloide é o melhor para H. Os autores sugerem combinar os dois."
 
**Ligação:** "Isso reforça a escolha de Siqueira para K, mas aponta outro estimador para H."
 
**Limitações:** "Não incluem Meyer nem o toro, e não testam a qualidade dos triângulos."
 
---
 
## Slide 14 · Rusinkiewicz (2004) (1 min)
 
**Fala:**
"Rusinkiewicz ajusta um tensor de curvatura por face, por mínimos quadrados, a partir das diferenças de normais. Depois gira esse tensor para o referencial de cada vértice e faz a média com pesos de área de Voronoi. Foi feito para malhas irregulares."
 
**Evidência:** "É exato na esfera, qualquer que seja o formato dos triângulos. Em cúbicas aleatórias, o erro normalizado é 0,30 sem ruído e 0,35 com 2% de ruído."
 
**Limitações:** "Fica indefinido com três vértices colineares, ou seja, em triângulo degenerado, e scans ruidosos exigem suavizar as normais antes."
 
**Ligação:** "É o estimador que Beaufort e Bawin usam."
 
**Transição:** "Juntando tudo, a síntese."
 
---
 
## Slide 15 · Como cada trabalho estima e usa a curvatura (1 min 30 s)
 
**Fala (linha por linha):**
"Siqueira usa Kim e diedros como sensor do erro. Su usa déficit angular e diedros como medidas a preservar. Beaufort e Bawin usam Rusinkiewicz para adaptar e dimensionar. Nebel e Chern usam um operador de forma por triângulo. Na última coluna: a avaliação do estimador é inexistente, parcial ou apenas qualitativa."
 
**Ênfase (achado):** "Cada trabalho usa um estimador diferente, e nenhum mede o erro do estimador em malhas ruins. É o achado principal."
 
---
 
## Slide 16 · O que a linha demonstra em números (45 s)
 
**Fala:**
"Os geradores funcionam. No método de Siqueira, o erro global cai de 60,1% para 0,15%. Beaufort gera 4,9 milhões de triângulos adaptados à curvatura. Bawin tem eficiência mediana acima de 0,8 em cerca de 190 malhas."
 
**Ênfase (cuidado):** "Nenhum desses números mede o erro do estimador de curvatura. Eles medem o gerador."
 
---
 
## Slide 17 · Estado da linha em 2026 (45 s)
 
**Fala:**
"O que está resolvido é o gerador: adaptação à curvatura em superfícies paramétricas e trianguladas, campos de tamanho e escala de milhões de elementos. O que fica em aberto é o sensor: a precisão do estimador, a dependência da qualidade da malha de entrada, as regiões com K ≈ 0 e as bordas, e as garantias que exigem ângulos mínimos."
 
**Nota:** "No CRAb não há trabalho novo sobre o tema desde 2016."
 
**Transição:** "O que dá para aproveitar tecnicamente?"
 
---
 
## Slide 18 · O que dá para reaproveitar de cada trabalho (1 min 15 s)
 
**Fala:**
"De Siqueira: a curvatura analítica como referência exata, o gerador com malhas de qualidade variada e os operadores de Kim e de diedros. De Su: as medidas integradas e a condição de ângulos mínimos, como hipótese a testar. De Beaufort e Bawin: um caso real de uso de Rusinkiewicz e a fórmula do tamanho. De Nebel e Chern: um estimador por face alternativo. E de Meyer, Magid e Rusinkiewicz: os estimadores de comparação e as métricas."
 
---
 
# Slide 19 · Uma avaliação de estimadores montada com essas peças (1 min)
 
**Fala:**
"Juntando peças dos trabalhos analisados, dá para montar um experimento completo para testar estimadores de curvatura: superfícies com curvatura exata, de Siqueira; malhas de qualidade variada, de Siqueira e Beaufort; os estimadores de Meyer, Kim, Rusinkiewicz e Magid; as métricas de erro de Magid e Su; e o impacto no tamanho dos triângulos, de Bawin."
 
**Ênfase:** "Como o gerador produz a mesma superfície com malhas diferentes, qualquer mudança no erro vem da malha. Os trabalhos já fornecem tudo; só falta montar e rodar a avaliação."
 
**Transição:** "Mas algumas peças exigem cuidado."

 
---
 
## Slide 20 · O que reaproveitar com cuidado (45 s)
 
**Fala:**
"A curvatura analítica só existe em superfícies paramétricas: serve para avaliar, não para decidir. O erro relativo explode perto de zero, então é melhor usar erro absoluto e RMSE(raiz do erro quadrático médio). Entrada mal resolvida gera curvaturas extremas, como Bawin relata. E os parâmetros dos métodos são calibrados à mão."
 
**Transição:** "A partir daí, sugestões de pesquisa."
 
---
 
## Slide 21 · O que os trabalhos oferecem e o que deixam em aberto (45 s)
 
**Fala:**
"Os trabalhos oferecem superfícies de teste, métricas, malhas de qualidade variada, uma troca de operador e tempos de geração. Fica em aberto: ruído controlado, separar erro pontual de integrado, relacionar qualidade e erro, escolher o estimador sem a curvatura analítica e medir o custo dos estimadores isoladamente."
 
---
 
## Slide 22 · Seis trabalhos que podem sair destes artigos (1 min 15 s)
 
**Fala (um por cartão):**
- **A:** "Comparar Meyer, Kim, Rusinkiewicz e paraboloide em esfera, toro, sela e elipsoide."
- **B:** "Usar o gerador de Siqueira para relacionar qualidade e erro."
- **C:** "Generalizar a troca de operador em K ≈ 0, escolhendo por indicadores de qualidade."
- **D:** "Aplicar o campo de tamanhos de Bawin com estimadores diferentes em malhas ruins."
- **E:** "Medir a robustez a ruído e perturbação."
- **F:** "Medir o custo no laço."
 
**Ênfase:** "A e B são a base das demais."
 
---
 
## Slide 23 · Como as sugestões se encadeiam (45 s)
 
**Fala:**
"A base empírica é A, B e D. A estratégia adaptativa, C e F, só faz sentido se B mostrar relação entre qualidade e erro. A validação vem com E. Se a estratégia não render, A, B, D e E já formam um estudo experimental de condições de falha."
 
**Ênfase:** "Em malhas reais não há curvatura analítica."
 
---
 
## Slide 24 · Três conclusões (1 min)
 
**Fala:**
1. "A geração adaptativa guiada por curvatura é madura, do CRAb aos trabalhos recentes."
2. "O estimador é sempre um componente fixo: cada trabalho escolhe um, e nenhum mede seu erro em malhas ruins."
3. "Há espaço para um trabalho no estimador, e o método de Siqueira et al. oferece um ambiente de teste com curvatura analítica para isso."
 
"Obrigado. Fico à disposição para perguntas."
 
---
 
## Slide 25 · Referências (deixar na tela durante as perguntas)
 
---
 
## Perguntas prováveis da banca
 
| Pergunta | Resposta curta |
|---|---|
| Por que esses trabalhos e não outros? | Todos adaptam a malha à curvatura e têm texto aberto. Su (2019), Beaufort e Bawin (2020) e Nebel & Chern (2023) são os mais recentes encontrados. |
| Qual estimador é melhor? | Nenhum dos trabalhos compara. Magid et al. indicam Gauss-Bonnet para K e paraboloide para H em dados sintéticos, mas sem Meyer nem Rusinkiewicz. Essa é a sugestão A. |
| Por que a curvatura analítica é um problema? | Ela guia o laço de Siqueira, mas não existe em malhas reais. Beaufort e Bawin dependem só do estimador. |
| Por que o artigo do IMR não foi lido na íntegra? | É pago; o método foi conferido na reprodução de Sombra (2016). |
| Por que os trabalhos do Gmsh são relevantes? | Usam um estimador clássico (Rusinkiewicz) em malhas reais e relatam que entrada ruim gera curvaturas extremas, exatamente o problema de robustez. |
 
