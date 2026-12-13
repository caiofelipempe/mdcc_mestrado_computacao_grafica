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

- Implementar, do zero e em C puro, os métodos clássicos para calcular **autopares** $(\lambda, v)$ com $A v = \lambda v$
- Testá-los em **matrizes simétricas aleatórias** de tamanhos 3, 5 e 10
- Comparar os métodos em:
  - **convergência**: se convergiu e em quantas iterações
  - **tempo**
  - **precisão**: erro nos autovalores, resíduo e ortogonalidade de $V$

---

# Por que matrizes simétricas?

> Matrizes simétricas têm autovalores **reais** e autovetores **ortonormais**:
> $$A = V \Lambda V^T$$

- Todos os métodos podem trabalhar só com transformações **ortogonais**, que são numericamente estáveis
- Dá para verificar o resultado: $V^T A V$ deve sair **diagonal** e $V^T V$ deve ser a **identidade**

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
  - diagonal e triangulares
  - **simétrica**: sorteia o triângulo superior e espelha
  - ortogonal: Gram-Schmidt modificado com reortogonalização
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

Os autovetores saem **unitários** e com a componente de maior módulo **positiva**. Assim os métodos podem ser comparados diretamente.

---

# Critério de parada: potência e inversa

Pelo **resíduo**:

$$\|A v - \lambda v\| \le \text{tol} \cdot \max(1, |\lambda|)$$

> Usar a variação de $v$ falharia: com $\lambda < 0$, o vetor troca de sinal a cada iteração.

---

# Critério de parada: métodos completos

**QR e Jacobi**: pela norma dos elementos fora da diagonal

$$\sqrt{\textstyle\sum_{i \ne j} a_{ij}^2} \le \text{tol} \cdot \|A\|_F$$

**Householder + QR**: **deflação**. Cada subdiagonal $t_{i,i-1}$ é zerada quando fica desprezível em relação aos seus vizinhos na diagonal.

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
- O elemento $(i, j)$ decai como $|\lambda_j / \lambda_i|^k$: convergência **linear**, ditada pelo par de autovalores de **módulos mais próximos**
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
- Não forma $Q$. Aplica rotações de Givens que "perseguem" o *bulge* (o elemento que sai da faixa tridiagonal) até ele sair do bloco: $O(n)$ por passo em $T$

---

# Householder + QR implícito: deflação

- Quando $t_{h,h-1} \approx 0$, o problema se divide em dois blocos independentes e $h$ diminui
- Os passos seguintes trabalham só no bloco que ainda não convergiu

> Convergência praticamente **cúbica**: cerca de 2 iterações por autovalor.
> Este método serve de **referência** para os demais no relatório.

---

# Pós-processamento comum

Ao final, `decomposition_from` monta o resultado da mesma forma para os três métodos completos:

1. lê os autovalores na **diagonal** da matriz final
2. ordena em ordem **crescente**, trocando junto as colunas de $V$
3. fixa o **sinal** de cada autovetor

---

# Verificações do relatório

Para cada método completo, o relatório imprime:

- $\max_j \|A v_j - \lambda_j v_j\|$: **resíduo**
- $\max |V^T V - I|$: **ortogonalidade**
- $V^T A V$: deve sair **diagonal**, com os autovalores na diagonal
- $\max |\lambda - \lambda_{\text{ref}}|$: **erro** em relação ao Householder

Para a potência e a inversa, imprime $A v$ e $\lambda v$ lado a lado.

---

<!-- _class: code -->

# Fluxo do programa

```c
int main(int argc, char **argv)
{
    size_t sizes[MAX_SIZES];
    const size_t count = parse_sizes(argc, argv, sizes);   // padrão: 3, 5, 10
    if (count == 0)
        return 1;

    freopen(REPORT_FILE, "w", stdout);                     // saída → relatório.txt
    srand(SEED);                                           // semente 42: reproduzível
    print_report_header();

    CaseSummary cases[MAX_SIZES];
    size_t done = 0;
    for (size_t i = 0; i < count; ++i)
        if (run_case(sizes[i], &cases[done]))              // um caso n×n
            ++done;

    print_summary(cases, done);
    return done == count ? 0 : 1;
}
```

---

# Um caso: `run_case`

1. gera a matriz simétrica aleatória $A$ ($n \times n$)
2. roda os três métodos completos: Iteração QR, Jacobi e Householder + QR
3. usa o **Householder como referência** dos autovalores
4. roda a potência e a potência inversa ($\sigma = 0$)
5. compara cada resultado com a referência e preenche a linha do resumo

---

# Configuração do experimento

| Parâmetro | Valor |
|---|---|
| Elementos de $A$ | uniformes em $[-10, 10]$, simétrica |
| Semente | 42 |
| Tolerância | $10^{-10}$ |
| Limite de iterações | 20000 (Jacobi: 100 varreduras) |
| Tamanhos | $3 \times 3$, $5 \times 5$, $10 \times 10$ |
| Referência | Householder + QR |

---

# Como compilar e rodar

```bash
cmake -B build && cmake --build build
./build/algebra_linear          # tamanhos padrão
./build/algebra_linear 4 8 20   # tamanhos escolhidos
```

O relatório é gravado em `relatório.txt`.

---

# Caso 3×3: entrada e espectro

$$A = \begin{bmatrix} -9.331 & -3.401 & 3.813 \\ -3.401 & -1.550 & -5.875 \\ 3.813 & -5.875 & -4.997 \end{bmatrix}$$

Espectro de referência: $\lambda = (-11.549,\; -8.980,\; 4.651)$

- Potência: $|\lambda_2/\lambda_1| = 0.7775$, converge para $\lambda = -11.549$
- Inversa: $|\lambda_n/\lambda_{n-1}| = 0.5179$, converge para $\lambda = 4.651$

---

# Caso 3×3: diagonalização

$$V^T A V = \begin{bmatrix} -11.54937 & 0 & 0 \\ 0 & -8.98016 & 0 \\ 0 & 0 & 4.65123 \end{bmatrix}$$

Os **três** métodos completos produzem o mesmo $V$ até a 5ª casa decimal.

---

# Resultados: 3×3

| Método | Iter. | Tempo (ms) | Erro em $\lambda$ | Resíduo |
|---|---:|---:|---:|---:|
| Iteração QR | 83 | 0.079 | 4.6e-14 | 9.5e-10 |
| Jacobi | 3 | 0.006 | 3.6e-15 | 3.3e-11 |
| Householder | 4 | 0.028 | (ref) | 6.8e-10 |
| Potência | 92 | 0.013 | 3.6e-15 | 1.1e-09 |
| Inversa | 41 | 0.007 | 8.9e-16 | 2.4e-10 |

---

# Resultados: 5×5

| Método | Iter. | Tempo (ms) | Erro em $\lambda$ | Resíduo |
|---|---:|---:|---:|---:|
| Iteração QR | 159 | 0.416 | 2.7e-14 | 2.1e-09 |
| Jacobi | 4 | 0.010 | 2.8e-14 | 9.3e-11 |
| Householder | 8 | 0.009 | (ref) | 5.7e-10 |
| Potência | 45 | 0.013 | 2.5e-14 | 1.8e-09 |
| Inversa | 98 | 0.030 | 4.4e-15 | 4.0e-10 |

---

# Resultados: 10×10

| Método | Iter. | Tempo (ms) | Erro em $\lambda$ | Resíduo |
|---|---:|---:|---:|---:|
| Iteração QR | **1616** | **31.734** | 1.6e-13 | 4.1e-09 |
| Jacobi | 5 | 0.080 | 7.1e-14 | 3.7e-10 |
| Householder | 22 | 0.056 | (ref) | 1.2e-11 |
| Potência | 66 | 0.065 | 3.6e-14 | 2.7e-09 |
| Inversa | 31 | 0.037 | 1.3e-15 | 2.1e-10 |

Todos os métodos **convergiram** em todos os casos.

---

# Precisão: autovalores e resíduos

- **Autovalores**: todos os métodos concordam com a referência até **$10^{-13}$** ou menos, próximo da precisão de máquina ($\approx 10^{-16} \cdot |\lambda|$)
- **Resíduos** entre $10^{-11}$ e $10^{-9}$, sempre abaixo de $\text{tol} \cdot \max(1, |\lambda|)$
  - Potência, inversa e QR param **logo depois** de cruzar o limite, porque convergem linearmente
  - Jacobi e Householder **passam do limite**, porque convergem mais rápido

---

# Precisão: autovetores

- **Ortogonalidade**: $|V^T V - I| \le 2 \cdot 10^{-14}$ em todos os casos, já que só são usadas transformações ortogonais
- $V^T A V$ sai diagonal em todas as casas impressas
- Na potência e na inversa, $A v$ e $\lambda v$ coincidem em todas as casas impressas

---

# Por que a Iteração QR é tão lenta?

O elemento fora da diagonal decai como $r^k$, onde $r$ é a **maior razão** $|\lambda_{i+1}/\lambda_i|$ entre autovalores consecutivos em módulo.

| n | Par mais próximo | $r$ | Iterações | $r^{\text{iter}}$ |
|---|---|---:|---:|---:|
| 3 | 8.980 / 11.549 | 0.778 | 83 | $\approx 9 \cdot 10^{-10}$ |
| 5 | 11.072 / 12.695 | 0.872 | 159 | $\approx 4 \cdot 10^{-10}$ |
| 10 | 16.944 / 17.184 | **0.986** | **1616** | $\approx 1 \cdot 10^{-10}$ |

---

# Iteração QR: leitura dos números

> A teoria explica bem o resultado: a iteração para quando $r^k \approx \text{tol}$.

- No 10×10, dois autovalores com módulos muito próximos (16.94 e 17.18) fazem o QR precisar de **mais de 1600 iterações**
- Cada iteração custa $O(n^3)$, então o tempo cresce muito: **31.7 ms**, contra menos de 0.1 ms dos outros métodos

---

# Potência e potência inversa: razões

O número de iterações acompanha a **razão de convergência**:

| n | Potência $\lvert\lambda_2/\lambda_1\rvert$ | Iter. | Inversa $\lvert\lambda_n/\lambda_{n-1}\rvert$ | Iter. |
|---|---:|---:|---:|---:|
| 3 | 0.7775 | 92 | 0.5179 | 41 |
| 5 | **0.5144** | **45** | **0.7818** | **98** |
| 10 | 0.7017 | 66 | 0.4974 | 31 |

---

# Potência e potência inversa: leitura

- O que manda é a **razão**, não o tamanho $n$. O 5×5 é o caso mais rápido da potência e o mais lento da inversa.
- Em cada método, mais razão significa mais iterações:
  - potência: 0.51 → 45, 0.70 → 66, 0.78 → 92
  - inversa: 0.50 → 31, 0.52 → 41, 0.78 → 98
- A inversa custa só $O(n^2)$ por iteração, porque a fatoração LU é feita uma vez

---

# Jacobi × Householder + QR: iterações

| n | Jacobi (varreduras) | Householder (iterações) | Iteração QR (iterações) |
|---|---:|---:|---:|
| 3 | 3 | 4 | 83 |
| 5 | 4 | 8 | 159 |
| 10 | 5 | 22 | 1616 |

> Os tempos são de **uma** execução e variam um pouco a cada rodada. O que importa é a ordem de grandeza.

---

# Jacobi × Householder + QR: leitura

- **Jacobi**: poucas varreduras, que crescem devagar com $n$ (convergência quadrática). Tem o **menor resíduo** nos casos 3 e 5. É simples de implementar.
- **Householder + QR**: cerca de **2 iterações por autovalor**, e cada passo custa $O(n)$ na tridiagonal. No 10×10 é **cerca de 570 vezes mais rápido** que a Iteração QR.
- Para $n$ grande, Householder + QR é o padrão das bibliotecas (LAPACK): a tridiagonalização $O(n^3)$ é feita uma vez e o resto é barato

---

# Conclusões

- Todos os métodos convergiram e **concordam até $\sim 10^{-13}$** nos autovalores, com autovetores ortonormais até $\sim 10^{-14}$
- A velocidade de convergência é governada pelas **razões entre autovalores**, e o relatório confirma isso numericamente
- A **Iteração QR sem deslocamento** é didática, mas pouco prática: é lenta quando há autovalores de módulos próximos
- **Deslocamento e deflação** (Householder + QR) e **rotações locais** (Jacobi) resolvem esse problema

---

# Quando usar cada método

| Quero... | Método |
|---|---|
| o maior $\lvert\lambda\rvert$ | Potência |
| o $\lambda$ mais próximo de $\sigma$ | Potência inversa |
| todos os autopares, $n$ pequeno | Jacobi |
| todos os autopares, $n$ grande | Householder + QR |
