---
marp: true
paginate: true
math: mathjax

style: |
  section {
    background-color: #e5f8e7;
    color: #5C4033;
    font-family: 'Georgia', serif;
    padding: 50px;
  }

  h1 {
    color: #A63D40;
    border-bottom: 4px solid #D4A017;
    padding-bottom: 8px;
  }

  h2 {
    color: #556B2F;
  }

  h3 {
    color: #7A4E2D;
  }

  strong {
    color: #A63D40;
  }

  ul li::marker {
    color: #D4A017;
  }

  blockquote {
    background: #F3E7CF;
    border-left: 6px solid #A63D40;
    padding: 10px 20px;
    border-radius: 10px;
  }

  code {
    background: #EFE2C1;
    color: #5C4033;
    border-radius: 4px;
    padding: 2px 6px;
  }

  pre {
    background: #EFE2C1;
    border-left: 6px solid #556B2F;
    border-radius: 10px;
    padding: 15px;
    font-size: 0.7em;
  }

  table {
    border-collapse: collapse;
    font-size: 0.75em;
  }

  th {
    background-color: #556B2F;
    color: white;
  }

  td {
    background-color: #FDF8F0;
  }

  th, td {
    border: 1px solid #D9C4A5;
    padding: 6px 10px;
  }

  section.small {
    font-size: 0.85em;
  }

  section.code pre {
    font-size: 0.55em;
  }
---

# Autovalores e autovetores de matrizes simétricas

## Implementação em C e relatório comparativo

Métodos: **Potência**, **Potência inversa**, **Iteração QR**, **Jacobi** e **Householder + QR**

---

# Objetivo

- Implementar os métodos clássicos para calcular **autopares** $(\lambda, v)$ com $A v = \lambda v$
- Testá-los em matrizes simétricas de tamanhos 3, 5 e 10, **geradas a partir de autopares sorteados**
- Comparar os métodos em:
  - **convergência**: se convergiu e em quantas iterações
  - **tempo**
  - **precisão**: erro nos autovalores e nos autovetores em relação aos **valores exatos**
- Provocar **exceções** com autovalores escolhidos: zero, repetidos e de mesmo módulo

---

# Por que matrizes simétricas?

> Matrizes simétricas têm autovalores **reais** e autovetores **ortonormais**:
> $$A = V \Lambda V^T$$

- Todos os métodos podem trabalhar só com transformações **ortogonais**, que são numericamente estáveis
- Dá para verificar o resultado: $V^T A V$ deve sair **diagonal** e $V^T V$ deve ser a **identidade**
- E dá para fazer o caminho inverso: **escolher** os autopares e montar a matriz

---

# Gerando a matriz a partir dos autopares

$$A = Q \Lambda Q^T = \sum_{k=1}^{n} \lambda_k \, q_k q_k^T$$

1. **Autovetores**: colunas de uma matriz ortogonal aleatória $Q$ (Gram-Schmidt modificado sobre uma matriz sorteada)
2. **Autovalores**: uniformes em $[-10, 10]$, em ordem crescente
3. **Matriz**: $A = Q \Lambda Q^T$, que é **sempre simétrica** e tem exatamente esses autopares

> Existe um **gabarito**: cada método é comparado com os autopares exatos.

---

# Geração no código

```c
Matrix *matrix_symmetric_from_eigen(const Matrix *q, const double *values)
{
    ...
    // a(i, j) = Σₖ q(i, k)·λₖ·q(j, k)
    for (size_t i = 0; i < n; ++i)
        for (size_t j = i; j < n; ++j)
        {
            double s = 0.0;
            for (size_t k = 0; k < n; ++k)
                s += matrix_get(q, i, k) * values[k] * matrix_get(q, j, k);
            matrix_set(a, i, j, s);
            matrix_set(a, j, i, s);   // espelha: simetria exata
        }
    return a;
}
```

`matrix_random_symmetric_from_eigen` sorteia $Q$ e $\lambda$, fixa o sinal das colunas de $Q$ (a mesma convenção dos métodos) e chama `matrix_symmetric_from_eigen`.

---

# Organização do código

| Arquivo | Conteúdo |
|---|---|
| `linear_algebra.h` | tipo `Matrix`, declarações e constantes do experimento |
| `linear_algebra.c` | geradores, verificações, operações, fatorações, autovalores e relatório |
| `main.c` | só a função `main` |
| `CMakeLists.txt` | compila o executável `algebra_linear` (C11 + `libm`) |

---

# O tipo `Matrix`

```c
typedef struct {
    double *data;   // row-major: a(i, j) = data[i*cols + j]
    size_t rows;
    size_t cols;
} Matrix;
```

- Os elementos ficam em um único vetor, linha após linha
- Acesso por `matrix_get`, `matrix_set` e `matrix_at` (funções `static inline`)

---

# Blocos de base: geradores e verificações

- **Geradores** usam `rand()` com semente fixa:
  - diagonal, triangulares e simétrica
  - ortogonal: Gram-Schmidt modificado com reortogonalização
  - **simétrica a partir de autopares**: $A = Q \Lambda Q^T$
- **Verificações** com tolerância: `matrix_is_symmetric`, `is_diagonal`, `is_orthogonal`...

---

# Blocos de base: operações e fatorações

- **Operações**: transposta, produto, $A x$ e norma de Frobenius
- **Fatorações** usadas pelos métodos:
  - **QR de Householder**: $A = QR$ (na Iteração QR)
  - **Tridiagonalização de Householder**: $A = Q T Q^T$ (em Householder + QR)
  - **LU com pivoteamento parcial**: $PA = LU$ (na Potência inversa)

---

# Resultado de um autopar: `EigenPair`

Usado pela **Potência** e pela **Potência inversa**.

```c
typedef struct {
    double value;
    double *vector;
    size_t n;
    int iterations;
    bool converged;
    double residual;   // ||Av - λv||₂
} EigenPair;
```

---

# Todos os autopares: `EigenDecomposition`

Usado pela **Iteração QR**, pelo **Jacobi** e pelo **Householder + QR**.

```c
typedef struct {
    double *values;    // em ordem crescente
    Matrix *vectors;   // coluna j = autovetor de values[j]
    size_t n;
    int iterations;
    bool converged;
} EigenDecomposition;
```

Os autovetores saem **unitários** e com a componente de maior módulo **positiva**. Assim os métodos podem ser comparados diretamente entre si e com o gabarito.

---

# Critério de parada: potência e inversa

Pelo **resíduo**:

$$\|A v - \lambda v\| \le \text{tol} \cdot \max(1, |\lambda|)$$

> Usar a variação de $v$ falharia: com $\lambda < 0$, o vetor troca de sinal a cada iteração.

---

# Critério de parada: métodos completos

**QR e Jacobi**: pela norma dos elementos fora da diagonal

$$\sqrt{\textstyle\sum_{i \ne j} a_{ij}^2} \le \text{tol} \cdot \max(1, \|A\|_F)$$

**Householder + QR**: **deflação**. Cada subdiagonal $t_{i,i-1}$ é zerada quando fica desprezível em relação aos seus vizinhos na diagonal ($\le \text{tol} \cdot (|t_{i-1,i-1}| + |t_{ii}|)$) ou abaixo de $\text{tol} \cdot \max(1, \|A\|_F)$.

Valores usados: $\text{tol} = 10^{-10}$, no máximo 20000 iterações (100 varreduras no Jacobi).

---

# Método da potência

$$v_{k+1} = \frac{A v_k}{\|A v_k\|}, \qquad \lambda_k = v_k^T A v_k \quad \text{(quociente de Rayleigh)}$$

- Converge para o autovalor de **maior módulo** $\lambda_1$
- Taxa de convergência $\left|\lambda_2 / \lambda_1\right|$: quanto mais próximo de 1, mais lento
- Não converge se $|\lambda_1| = |\lambda_2|$ com $\lambda_1 \ne \lambda_2$ (por exemplo, $\lambda$ e $-\lambda$)
- Chute inicial: $v_0 = (1, \dots, 1)$

---

# Método da potência inversa (com deslocamento $\sigma$)

Aplica a potência a $(A - \sigma I)^{-1}$, cujos autovalores são $\dfrac{1}{\lambda_i - \sigma}$.

- O dominante é o $\lambda$ **mais próximo de $\sigma$**. Com $\sigma = 0$, é o de **menor módulo**.
- Não calcula a inversa: fatora $A - \sigma I = LU$ **uma vez** e, a cada iteração, resolve um sistema em $O(n^2)$
- Taxa de convergência: $|\lambda_n / \lambda_{n-1}|$, com os autovalores ordenados por módulo

---

# Potência e inversa no código

Os dois métodos usam o mesmo laço (`eigen_iterate`) e mudam apenas o passo:

```c
static void step_power(const void *ctx, const double *in, double *out)
{
    matrix_mul_vec((const Matrix *)ctx, in, out);   // out = A·in
}

static void step_inverse_power(const void *ctx, const double *in, double *out)
{
    lu_solve((const LU *)ctx, in, out);   // resolve (A − σI)·out = in
}
```

---

# Iteração QR (sem deslocamento)

$$A_k = Q_k R_k, \qquad A_{k+1} = R_k Q_k = Q_k^T A_k Q_k, \qquad V \leftarrow V Q_k$$

- Cada $A_{k+1}$ é **semelhante** a $A_k$ e tende a uma matriz **diagonal** (no caso simétrico)
- O produto dos $Q_k$ acumula os **autovetores**
- Com os autovalores ordenados por módulo, o elemento $(i, j)$ com $i > j$ decai como $|\lambda_i / \lambda_j|^k$: convergência **linear**, ditada pelo par de autovalores de **módulos mais próximos**
- Custo por iteração: um QR completo mais dois produtos de matrizes, ou seja $O(n^3)$

---

# Jacobi cíclico: a rotação

Para cada par $(p, q)$ com $p < q$, aplica uma rotação $J(p, q, \theta)$ que **zera** $a_{pq}$:

$$A \leftarrow J^T A J, \qquad V \leftarrow V J$$

$$\theta = \frac{a_{qq} - a_{pp}}{2 a_{pq}}, \qquad t = \tan\theta = \frac{\operatorname{sign}(\theta)}{|\theta| + \sqrt{\theta^2 + 1}}$$

A raiz menor dá uma rotação de no máximo 45°, que é mais estável.

---

# Jacobi cíclico: propriedades

- Uma **varredura** percorre todos os pares $(p, q)$ acima da diagonal
- Um elemento zerado volta a ficar não nulo depois, mas a soma $\sum_{i \ne j} a_{ij}^2$ **sempre diminui**
- Convergência **quadrática** depois das primeiras varreduras
- Custo por varredura: $\frac{n(n-1)}{2}$ rotações de custo $O(n)$ cada, ou seja $O(n^3)$

---

# Householder + QR implícito: etapas

**1) Tridiagonalização**: $A = Q T Q^T$, com reflexões de Householder

**2) QR implícito com deslocamento de Wilkinson** na tridiagonal $T$

- $\mu$ = autovalor do bloco $2 \times 2$ do canto inferior que está mais próximo de $t_{hh}$
- Não forma $Q$. Aplica rotações de Givens que "perseguem" o *bulge* (o elemento que sai da faixa tridiagonal) até ele sair do bloco
- Cada rotação custa $O(n)$ (duas linhas e duas colunas de $T$ e de $V$), sem produtos de matrizes

---

# Householder + QR implícito: deflação

- Quando $t_{h,h-1} \approx 0$, o problema se divide em dois blocos independentes e $h$ diminui
- Os passos seguintes trabalham só no bloco que ainda não convergiu

> Convergência praticamente **cúbica**: cerca de 1 a 2 iterações por autovalor.

---

# Pós-processamento comum

Ao final, `decomposition_from` monta o resultado da mesma forma para os três métodos completos:

1. lê os autovalores na **diagonal** da matriz final
2. ordena em ordem **crescente**, trocando junto as colunas de $V$
3. fixa o **sinal** de cada autovetor

---

# Verificações do relatório

Para cada método, o relatório imprime:

- $\max |\lambda - \lambda_{\text{exato}}|$: **erro nos autovalores**
- $\max \|v - v_{\text{exato}}\|$: **erro nos autovetores** (a menos do sinal)
- $\max_j \|A v_j - \lambda_j v_j\|$: **resíduo**
- $\max |V^T V - I|$ e $V^T A V$: **ortogonalidade** e **diagonalização**

Para a potência e a inversa, imprime também $A v$ e $\lambda v$ lado a lado.

Erros, resíduos e $\lambda$ saem em notação decimal com a **precisão máxima** do `double` (17 algarismos significativos). Nas tabelas dos slides, eles aparecem arredondados.

---

<!-- _class: code -->

# Fluxo do programa

```c
int main(int argc, char **argv)
{
    size_t sizes[MAX_SIZES];
    Generation gen;                                        // autopares ou --direta
    const size_t count = parse_args(argc, argv, sizes, &gen);  // padrão: 3, 5, 10
    if (count == 0)
        return 1;

    freopen(REPORT_FILE, "w", stdout);                     // saída → relatório.txt
    srand(SEED);                                           // semente 42: reproduzível
    print_report_header(gen);

    CaseSummary cases[MAX_SIZES + N_SPECIAL];
    size_t done = 0;
    for (size_t i = 0; i < count; ++i)
        if (run_case(sizes[i], gen, &cases[done]))         // um caso n×n
            ++done;
    for (size_t i = 0; i < N_SPECIAL; ++i)
        if (run_special_case(i, &cases[done]))             // zero, repetidos...
            ++done;

    print_summary(cases, done);
    return done == count + N_SPECIAL ? 0 : 1;
}
```

---

# Um caso: `run_case`

1. sorteia os autopares e monta $A = Q \Lambda Q^T$ ($n \times n$)
2. `run_methods`:
   - calcula as razões de convergência a partir dos autovalores **exatos**
   - roda os três métodos completos: Iteração QR, Jacobi e Householder + QR
   - roda a potência e a potência inversa ($\sigma = 0$)
   - compara cada resultado com os autopares exatos e preenche a linha do resumo

`run_special_case` faz o mesmo, mas com os autovalores **escolhidos** da tabela `SPECIAL_CASES`.

---

# Configuração do experimento

| Parâmetro | Valor |
|---|---|
| Autovetores | colunas de $Q$ ortogonal aleatória |
| Autovalores | uniformes em $[-10, 10]$ |
| Semente | 42 |
| Tolerância | $10^{-10}$ |
| Limite de iterações | 20000 (Jacobi: 100 varreduras) |
| Tamanhos | $3 \times 3$, $5 \times 5$, $10 \times 10$ |
| Casos especiais | $4 \times 4$, autovalores escolhidos |

---

# Como compilar e rodar

```bash
cmake -B build && cmake --build build
./build/algebra_linear              # tamanhos padrão
./build/algebra_linear 4 8 20       # tamanhos escolhidos
./build/algebra_linear --direta     # elementos sorteados diretamente
```

- **Padrão**: $A = Q \Lambda Q^T$ a partir de autopares sorteados; erros medidos contra os **exatos**
- **`--direta`**: elementos de $A$ sorteados em $[-10, 10]$; sem gabarito, a referência é o **Householder**

O relatório é gravado em `relatório.txt`.

---

<!-- _class: code -->

# Saída do relatório: precisão máxima

```text
  >> Iteracao QR                                  (caso 3x3)
  convergiu            : sim
  iteracoes            : 36
  max ||Av - lambda v||: 0.0000000007879510394774354
  max |V^T V - I|      : 0.0000000000000042188474935755949
  max |lambda - exato| : 0.000000000000033750779948604759
  max ||v - v_exato||  : 0.000000000057074899058877469

  >> Potencia (maior |lambda|)
  lambda               : -9.5015212984297044
  lambda (exato)       : -9.5015212984297062
  |lambda - exato|     : 0.0000000000000017763568394002505
```

- 17 algarismos significativos, sem expoente e sem zeros à direita
- Só os ~16 primeiros são exatos: os últimos são ruído da representação binária

---

# Caso 3×3: autopares sorteados

$$\lambda = (-9.502,\; -2.700,\; 5.308)$$

$$Q = \begin{bmatrix} 0.948 & 0.313 & 0.062 \\ 0.157 & -0.628 & 0.762 \\ -0.277 & 0.712 & 0.645 \end{bmatrix}$$

- Potência: $|\lambda_2/\lambda_1| = 0.5586$, deve convergir para $\lambda = -9.502$
- Inversa: $|\lambda_n/\lambda_{n-1}| = 0.5087$, deve convergir para $\lambda = -2.700$

---

# Caso 3×3: matriz e diagonalização

$$A = Q \Lambda Q^T = \begin{bmatrix} -8.779 & -0.636 & 2.109 \\ -0.636 & 1.781 & 4.230 \\ 2.109 & 4.230 & 0.104 \end{bmatrix}$$

$$V^T A V = \begin{bmatrix} -9.50152 & 0 & 0 \\ 0 & -2.70015 & 0 \\ 0 & 0 & 5.30762 \end{bmatrix}$$

Os três métodos completos recuperam $V = Q$ até a 5ª casa decimal impressa.

---

# Resultados: 3×3

| Método | Iter. | Tempo (ms) | Erro $\lambda$ | Erro $v$ | Resíduo |
|---|---:|---:|---:|---:|---:|
| Iteração QR | 36 | 0.010 | 3.4e-14 | 5.7e-11 | 7.9e-10 |
| Jacobi | 3 | 0.002 | 3.6e-15 | 4.2e-16 | 7.6e-15 |
| Householder | 4 | 0.003 | 1.8e-15 | 3.5e-16 | 3.3e-15 |
| Potência | 42 | 0.002 | 1.8e-15 | 4.2e-11 | 6.3e-10 |
| Inversa | 38 | 0.002 | 8.9e-16 | 2.6e-11 | 2.1e-10 |

---

# Resultados: 5×5

$\lambda = (-3.029,\; 0.344,\; 7.773,\; 8.271,\; 9.671)$

| Método | Iter. | Tempo (ms) | Erro $\lambda$ | Erro $v$ | Resíduo |
|---|---:|---:|---:|---:|---:|
| Iteração QR | 340 | 0.198 | 6.8e-14 | 2.0e-09 | 1.0e-09 |
| Jacobi | 4 | 0.002 | 7.1e-15 | 7.9e-13 | 5.9e-12 |
| Householder | 8 | 0.003 | 1.2e-14 | 2.5e-12 | 2.7e-12 |
| Potência | 149 | 0.006 | 3.6e-15 | 6.5e-10 | 9.1e-10 |
| Inversa | 13 | 0.002 | 4.4e-16 | 1.7e-11 | 5.6e-11 |

---

# Resultados: 10×10

| Método | Iter. | Tempo (ms) | Erro $\lambda$ | Erro $v$ | Resíduo |
|---|---:|---:|---:|---:|---:|
| Iteração QR | **468** | **1.310** | 3.8e-14 | 5.2e-09 | 1.2e-09 |
| Jacobi | 5 | 0.010 | 1.4e-14 | 6.4e-11 | 2.7e-10 |
| Householder | 15 | 0.007 | 1.4e-14 | 3.6e-09 | 8.2e-10 |
| Potência | 206 | 0.022 | 0.0 | 9.7e-10 | 8.8e-10 |
| Inversa | 382 | 0.075 | 1.1e-16 | 7.9e-11 | 9.5e-11 |

Todos os métodos **convergiram** em todos os casos aleatórios.

---

# Precisão: autovalores e resíduos

- **Autovalores**: erro em relação aos exatos de no máximo **$7 \cdot 10^{-14}$**, próximo da precisão de máquina ($\approx 10^{-16} \cdot |\lambda|$)
- **Resíduos** entre $10^{-15}$ e $1.2 \cdot 10^{-9}$
  - Potência e inversa: abaixo de $\text{tol} \cdot \max(1, |\lambda|)$, que é o critério delas. Param **logo depois** de cruzá-lo, porque convergem linearmente
  - QR, Jacobi e Householder param pela norma fora da diagonal, então um resíduo pode passar de $\text{tol} \cdot |\lambda|$ (QR 10×10: $1.2 \cdot 10^{-9}$ para $\lambda = 5.54$)
  - Jacobi e Householder convergem mais rápido e **passam do limite**: no 3×3 chegam a $10^{-15}$

---

# Precisão: autovetores

- **Erro nos autovetores** entre $10^{-16}$ e $5.2 \cdot 10^{-9}$
- O erro do autovetor é da ordem de **resíduo ÷ distância ao autovalor vizinho**:
  - no 10×10, $5.543$ e $5.769$ estão a só $0.226$ de distância
  - Householder: $8.2 \cdot 10^{-10} / 0.226 \approx 3.6 \cdot 10^{-9}$ de erro nesses dois autovetores
  - Iteração QR: $1.2 \cdot 10^{-9} / 0.226 \approx 5.2 \cdot 10^{-9}$
- **Ortogonalidade**: $|V^T V - I| \le 1.1 \cdot 10^{-14}$ em todos os casos

---

# Por que a Iteração QR é tão lenta?

O elemento fora da diagonal decai como $r^k$, onde $r$ é a **maior razão** $|\lambda_{i+1}/\lambda_i|$ entre autovalores consecutivos em módulo. A iteração para quando $r^k$ chega a $\text{tol} \cdot \|A\|_F$.

| n | Par mais próximo | $r$ | Previsão $\frac{\ln(\text{tol}\,\|A\|_F)}{\ln r}$ | Iterações |
|---|---|---:|---:|---:|
| 3 | 5.308 / 9.502 | 0.559 | 35 | 36 |
| 5 | 7.773 / 8.271 | 0.940 | 327 | 340 |
| 10 | 5.543 / 5.769 | **0.961** | 506 | **468** |

---

# Iteração QR: leitura dos números

> A teoria prevê o número de iterações com erro de menos de 10%.

- O que manda é o **par de autovalores de módulos mais próximos**, não o tamanho $n$
- No 10×10, o par 5.54 / 5.77 ($r = 0.961$) faz o QR precisar de **468 iterações**, cada uma $O(n^3)$
- Tempo: **1.3 ms**, contra cerca de 0.01 ms do Jacobi e do Householder

---

# Potência e potência inversa: razões

A previsão $\ln(\text{tol}) / \ln r$ acerta o número de iterações:

| n | Potência $r$ | Prev. | Iter. | Inversa $r$ | Prev. | Iter. |
|---|---:|---:|---:|---:|---:|---:|
| 3 | 0.559 | 40 | 42 | 0.509 | 34 | 38 |
| 5 | 0.855 | 147 | 149 | **0.114** | **11** | **13** |
| 10 | 0.897 | 212 | 206 | **0.941** | **376** | **382** |

---

# Potência e potência inversa: leitura

- O que manda é a **razão**, não o tamanho $n$
- No 5×5, o menor autovalor ($0.344$) está bem isolado ($r = 0.114$): a inversa converge em **13 iterações**
- No 10×10, os menores módulos são parecidos ($0.588$ e $0.625$, $r = 0.941$): a inversa precisa de **382 iterações**
- A inversa custa só $O(n^2)$ por iteração, porque a fatoração LU é feita uma vez

---

# Jacobi × Householder + QR: iterações

| n | Jacobi (varreduras) | Householder (iterações) | Iteração QR (iterações) |
|---|---:|---:|---:|
| 3 | 3 · 0.002 ms | 4 · 0.003 ms | 36 · 0.010 ms |
| 5 | 4 · 0.002 ms | 8 · 0.003 ms | 340 · 0.198 ms |
| 10 | 5 · 0.010 ms | 15 · 0.007 ms | 468 · 1.310 ms |

> Os tempos são de **uma** execução e variam um pouco a cada rodada. O que importa é a ordem de grandeza.

---

# Jacobi × Householder + QR: leitura

- **Jacobi**: poucas varreduras, que crescem devagar com $n$ (convergência quadrática). Tem o **menor resíduo** no 10×10. É simples de implementar.
- **Householder + QR**: 1 a 2 **iterações por autovalor**, e cada passo só aplica rotações de Givens de custo $O(n)$. Tem o menor resíduo no 3×3 e no 5×5. No 10×10 é **cerca de 190 vezes mais rápido** que a Iteração QR.
- Para $n$ grande, Householder + QR é o padrão das bibliotecas (LAPACK): a tridiagonalização $O(n^3)$ é feita uma vez e o resto é barato

---

# Casos especiais: autovalores escolhidos

Mesma geração $A = Q \Lambda Q^T$ ($4 \times 4$, $Q$ sorteada), mas com $\Lambda$ escolhida para provocar exceções:

| Caso | $\lambda$ | O que testa |
|---|---|---|
| zero | $(-5,\ 0,\ 2,\ 7)$ | $A$ singular |
| repetido | $(-3,\ 2,\ 2,\ 6)$ | autovetor não é único |
| $\pm$ | $(-6,\ -1,\ 1,\ 6)$ | autovalores de **mesmo módulo** |
| iguais | $(4,\ 4,\ 4,\ 4)$ | $A = 4I$: todo vetor é autovetor |

---

# Casos especiais: convergência

Iterações de cada método (✗ = não convergiu em 20000; ERRO = não pôde ser aplicado):

| Método | zero | repetido | $\pm$ | iguais |
|---|---:|---:|---:|---:|
| Iteração QR | 68 | 57 | **✗** | 0 |
| Jacobi | 4 | 3 | 4 | 0 |
| Householder | 6 | 4 | 6 | 0 |
| Potência | 76 | 35 | **✗** | 1 |
| Inversa ($\sigma = 0$) | **ERRO** | 60 | **✗** | 1 |

Só **Jacobi** e **Householder + QR** funcionam em todos.

---

# Autovalor zero: $A$ singular

- A inversa com $\sigma = 0$ precisa fatorar $A - 0 \cdot I = A$
- A LU encontra um **pivô nulo** e o método devolve erro (`vector = NULL`)
- Os outros métodos não dependem de $A$ ser inversível: acham $\lambda = 0$ com erro $\sim 10^{-14}$

> Na prática, basta escolher outro $\sigma$: o problema é $\sigma$ coincidir com um autovalor, não $A$ ser singular.

---

# Autovalor repetido: autovetor não é único

- $\lambda = 2$ tem um **plano** de autovetores: qualquer base ortonormal dele serve
- Todos acham os $\lambda$ com erro $\le 3.4 \cdot 10^{-14}$ e resíduo pequeno, mas nos autovetores de $\lambda = 2$ o **erro $v$ vai a 0.47–0.94**
  - $v$ está certo (no plano), só não é a coluna de $Q$ sorteada
  - a potência acha $\lambda = 6$, que é simples, e não é afetada
- A inversa converge mesmo com razão $|\lambda_n/\lambda_{n-1}| = 1$: dentro do plano não há o que separar
  - quem manda é o próximo autovalor distinto: $r = 2/3$, previsão 57, real **60**

---

# Módulos iguais: $(-6, -1, 1, 6)$

- Potência, inversa e **Iteração QR sem deslocamento** separam os autovalores **pelo módulo**
  - $|{-6}| = |6|$ e $|{-1}| = |1|$: razão 1, **não convergem** em 20000 iterações
  - QR: autovalores errados em até 4.7; potência: $\lambda = 5.87$ contra $-6$
- **Jacobi** (rotações) e **Householder** (deslocamento de Wilkinson) não dependem do módulo: convergem em 4 e 6 iterações, com erro $\sim 10^{-15}$

---

# Autovalores iguais: $A = 4I$

- $A$ já é diagonal (a menos de arredondamento) e **todo vetor é autovetor**
- Todos param em **0 ou 1 iteração**, com $\lambda$ exato e resíduo $\sim 10^{-15}$
- Erro $v$ entre 0.63 e 1.3: cada método devolve uma base diferente de $Q$, **sem estar errado**

> Resíduo pequeno com erro $v$ grande só indica que o autovetor **não é único**: compare com o 10×10, onde autovalores **próximos** (não iguais) ampliavam o erro de $v$.

---

# Conclusões

- Gerar $A = Q \Lambda Q^T$ dá um **gabarito**: todos os métodos recuperam os autovalores até $\sim 10^{-14}$ e os autovetores até $\sim 10^{-9}$ ou melhor
- A velocidade de convergência é governada pelas **razões entre autovalores**, e o relatório confirma as previsões teóricas
- A **Iteração QR sem deslocamento** é didática, mas pouco prática: é lenta quando há autovalores de módulos próximos
- **Deslocamento e deflação** (Householder + QR) e **rotações locais** (Jacobi) resolvem esse problema
- Os casos especiais mostram os limites: $A$ singular derruba a inversa com $\sigma = 0$, módulos iguais travam potência, inversa e QR, e autovalores repetidos tornam o autovetor não único

---

# Quando usar cada método

| Quero... | Método |
|---|---|
| o maior $\lvert\lambda\rvert$ | Potência |
| o $\lambda$ mais próximo de $\sigma$ | Potência inversa |
| todos os autopares, $n$ pequeno | Jacobi |
| todos os autopares, $n$ grande | Householder + QR |
