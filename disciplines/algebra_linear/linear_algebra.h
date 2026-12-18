// linear_algebra.h
// ---------------------------------------------------------------------------
// Matriz densa rows×cols (row-major) e geradores/verificadores de matrizes
// especiais: diagonal, triangular, simétrica e ortogonal.
//
// Os geradores aleatórios usam rand(); chame srand(semente) antes para obter
// resultados reproduzíveis.
// ---------------------------------------------------------------------------
#pragma once

#include <stdbool.h>
#include <stddef.h>

typedef struct
{
    double *data; // rows*cols elementos, row-major: a(i, j) = data[i*cols + j]
    size_t rows;
    size_t cols;
} Matrix;

// Acesso ao elemento (i, j). Sem verificação de limites.
static inline double *matrix_at(Matrix *m, size_t i, size_t j)
{
    return &m->data[i * m->cols + j];
}

static inline double matrix_get(const Matrix *m, size_t i, size_t j)
{
    return m->data[i * m->cols + j];
}

static inline void matrix_set(Matrix *m, size_t i, size_t j, double value)
{
    m->data[i * m->cols + j] = value;
}

// ---------------------------------------------------------------------------
// Criação e destruição
// ---------------------------------------------------------------------------

// Cria matriz rows×cols zerada. Retorna NULL se rows ou cols for 0 ou se faltar memória.
Matrix *matrix_create(size_t rows, size_t cols);

// Cria a identidade n×n.
Matrix *matrix_identity(size_t n);

// Cria uma cópia de m.
Matrix *matrix_copy(const Matrix *m);

// Libera a matriz (aceita NULL).
void matrix_destroy(Matrix *m);

// ---------------------------------------------------------------------------
// Preenchimento e geradores aleatórios (valores uniformes em [lo, hi])
// ---------------------------------------------------------------------------

// Número aleatório uniforme em [lo, hi].
double random_uniform(double lo, double hi);

// Preenche todos os elementos de m com valores aleatórios.
void matrix_fill_random(Matrix *m, double lo, double hi);

// Diagonal n×n: diagonal aleatória, demais elementos zero.
Matrix *matrix_random_diagonal(size_t n, double lo, double hi);

// Triangular superior n×n: aleatória para j >= i, zero abaixo da diagonal.
Matrix *matrix_random_upper_triangular(size_t n, double lo, double hi);

// Triangular inferior n×n: aleatória para j <= i, zero acima da diagonal.
Matrix *matrix_random_lower_triangular(size_t n, double lo, double hi);

// Simétrica n×n: sorteia o triângulo superior e espelha.
Matrix *matrix_random_symmetric(size_t n, double lo, double hi);

// Ortogonal n×n (QᵀQ = I): Gram-Schmidt modificado, com reortogonalização,
// aplicado às colunas de uma matriz aleatória.
Matrix *matrix_random_orthogonal(size_t n);

// Matriz a partir dos autopares: os autovetores nas colunas e os autovalores em values.
//
// matrix_symmetric_from_eigen: A = Q·Λ·Qᵀ = Σ λₖ·qₖ·qₖᵀ. Sai sempre exatamente simétrica
// (só o triângulo superior é calculado e espelhado). Os autopares de A são
// (values[k], coluna k de q) somente se q for ortogonal.
Matrix *matrix_symmetric_from_eigen(const Matrix *q, const double *values);

// matrix_from_eigen: A = X·Λ·X⁻¹, com X qualquer matriz inversível. Os autopares de A são
// (values[k], coluna k de x), mas A em geral NÃO é simétrica (os autovetores não são
// ortogonais). NULL se x for singular.
Matrix *matrix_from_eigen(const Matrix *x, const double *values);

// Versões aleatórias: sorteiam os autovetores e os autovalores (uniformes em [lo, hi])
// e montam a matriz. Saídas: values (n elementos, alocado por quem chama) em ordem
// crescente e *vectors com a coluna k sendo o autovetor de values[k], unitário e com a
// componente de maior módulo positiva (a mesma convenção dos métodos de autovalor).

// Simétrica: autovetores = colunas de uma ortogonal aleatória; A = Q·Λ·Qᵀ.
Matrix *matrix_random_symmetric_from_eigen(size_t n, double lo, double hi, double *values,
                                           Matrix **vectors);

// Geral: autovetores = colunas de uma matriz aleatória; A = X·Λ·X⁻¹ (não simétrica).
Matrix *matrix_random_from_eigen(size_t n, double lo, double hi, double *values,
                                 Matrix **vectors);

// ---------------------------------------------------------------------------
// Verificações. tol é a tolerância absoluta para considerar um valor zero
// (use 0 para exigir igualdade exata).
// ---------------------------------------------------------------------------

bool matrix_is_square(const Matrix *m);

// a(i, j) = 0 para i != j.
bool matrix_is_diagonal(const Matrix *m, double tol);

// a(i, j) = 0 para i > j.
bool matrix_is_upper_triangular(const Matrix *m, double tol);

// a(i, j) = 0 para i < j.
bool matrix_is_lower_triangular(const Matrix *m, double tol);

// Quadrada e a(i, j) = a(j, i).
bool matrix_is_symmetric(const Matrix *m, double tol);

// Quadrada e QᵀQ = I.
bool matrix_is_orthogonal(const Matrix *m, double tol);

// ---------------------------------------------------------------------------
// Operações básicas
// ---------------------------------------------------------------------------

// Transposta (nova matriz).
Matrix *matrix_transpose(const Matrix *m);

// Produto a·b (nova matriz). NULL se as dimensões não forem compatíveis.
Matrix *matrix_multiply(const Matrix *a, const Matrix *b);

// y = m·x, com x de tamanho cols e y de tamanho rows.
void matrix_mul_vec(const Matrix *m, const double *x, double *y);

// Norma de Frobenius.
double matrix_frobenius_norm(const Matrix *m);

// Imprime a matriz em stdout.
void matrix_print(const Matrix *m, const char *name);

// ---------------------------------------------------------------------------
// Fatorações
// ---------------------------------------------------------------------------

// QR por reflexões de Householder: a (m×n) = q (m×m ortogonal) · r (m×n triangular
// superior). Retorna false se faltar memória.
bool matrix_qr(const Matrix *a, Matrix **q, Matrix **r);

// Redução de Householder à forma de Hessenberg: a = q · t · qᵀ, com t de Hessenberg
// superior (zero abaixo da subdiagonal) e q ortogonal. Retorna false se a não for
// quadrada ou faltar memória.
bool matrix_hessenberg(const Matrix *a, Matrix **q, Matrix **t);

// Tridiagonalização de uma matriz simétrica: a Hessenberg de uma simétrica é tridiagonal;
// o triângulo superior é espelhado do inferior para sair exatamente simétrica.
bool matrix_tridiagonalize(const Matrix *a, Matrix **q, Matrix **t);

// ---------------------------------------------------------------------------
// Inversa
//
// matrix_inverse identifica a estrutura da matriz e chama o método mais barato que
// se aplica. Os métodos específicos SUPÕEM a estrutura (não verificam) e retornam
// NULL se a matriz for singular. tol é a tolerância das verificações de estrutura.
// ---------------------------------------------------------------------------

// Escolhe o método: diagonal → triangular → ortogonal → simétrica definida positiva
// (Cholesky) → geral (LU com pivoteamento parcial). NULL se não for quadrada ou for singular.
Matrix *matrix_inverse(const Matrix *m, double tol);

// Diagonal: inverte cada elemento da diagonal. O(n).
Matrix *matrix_inverse_diagonal(const Matrix *m);

// Ortogonal: a inversa é a transposta. O(n²).
Matrix *matrix_inverse_orthogonal(const Matrix *m);

// Triangular superior: substituição regressiva, coluna a coluna. O(n³/3).
Matrix *matrix_inverse_upper_triangular(const Matrix *m);

// Triangular inferior: substituição progressiva, coluna a coluna. O(n³/3).
Matrix *matrix_inverse_lower_triangular(const Matrix *m);

// Simétrica definida positiva: m = L·Lᵀ (Cholesky), m⁻¹ = L⁻ᵀ·L⁻¹.
// NULL se a matriz não for definida positiva.
Matrix *matrix_inverse_spd(const Matrix *m);

// Geral: P·m = L·U (pivoteamento parcial) e resolve m·x = eⱼ para cada coluna.
Matrix *matrix_inverse_general(const Matrix *m);

// ---------------------------------------------------------------------------
// Autovalores e autovetores
//
// Critérios de parada:
//   * potência / potência inversa: ‖A·v − λ·v‖ ≤ tol·max(1, |λ|);
//   * QR e Jacobi: elementos abaixo da diagonal ≤ tol·‖A‖_F;
//   * Householder+QR: deflação de cada subdiagonal desprezível.
// ---------------------------------------------------------------------------

// Um autopar (λ, v), com v unitário e com a componente de maior módulo positiva.
typedef struct
{
    double value;
    double *vector; // n elementos; NULL em caso de erro
    size_t n;
    int iterations;
    bool converged;
    double residual; // ‖A·v − λ·v‖₂
} EigenPair;

// Todos os autopares de uma matriz, em ordem crescente de autovalor.
// A coluna j de vectors é o autovetor (unitário) de values[j].
typedef struct
{
    double *values; // n elementos; NULL em caso de erro
    Matrix *vectors;
    size_t n;
    int iterations; // iterações (QR) ou varreduras (Jacobi)
    bool converged;
} EigenDecomposition;

void eigen_pair_destroy(EigenPair *p);
void eigen_decomposition_destroy(EigenDecomposition *d);

// Maior ‖A·vⱼ − λⱼ·vⱼ‖₂ entre os autopares da decomposição.
double eigen_decomposition_residual(const Matrix *a, const EigenDecomposition *d);

// Método da potência: autovalor de MAIOR módulo. v0 é o chute inicial (NULL → (1, ..., 1)).
// Converge com taxa |λ₂/λ₁|; não converge se |λ₁| = |λ₂| com λ₁ ≠ λ₂ (ex.: λ e −λ).
EigenPair eigen_power(const Matrix *a, const double *v0, double tol, int max_iter);

// Método da potência inversa com deslocamento: autovalor MAIS PRÓXIMO de shift
// (shift = 0 → menor |λ|). (A − shift·I) é fatorada uma vez (LU); falha (vector = NULL)
// se shift for exatamente um autovalor.
EigenPair eigen_inverse_power(const Matrix *a, double shift, const double *v0, double tol,
                              int max_iter);

// Iteração QR sem deslocamento: Aₖ = Qₖ·Rₖ, Aₖ₊₁ = Rₖ·Qₖ, V ← V·Qₖ. Aceita matrizes não
// simétricas com autovalores reais: Aₖ tende a uma triangular superior T e os autovetores
// saem de T por substituição regressiva (numa simétrica, T é diagonal e V já os contém).
// Lenta quando há autovalores de módulo próximo; não converge se |λᵢ| = |λⱼ| com λᵢ ≠ λⱼ.
EigenDecomposition eigen_qr_iteration(const Matrix *a, double tol, int max_iter);

// Jacobi cíclico: rotações de Givens que zeram cada a(q, p) abaixo da diagonal,
// triangularizando o bloco 2×2 (p, q) com o autovetor do seu maior autovalor. A tende a
// uma triangular superior T (diagonal, se A for simétrica) e os autovetores saem de T
// como na Iteração QR. Precisa de autovalores reais; em matrizes não simétricas a
// convergência não é garantida. max_sweeps limita as varreduras completas.
EigenDecomposition eigen_jacobi(const Matrix *a, double tol, int max_sweeps);

// Householder + QR: reduz à forma de Hessenberg com Householder (tridiagonal, se A for
// simétrica) e aplica QR implícito com deslocamento de Wilkinson e deflação. A tende a
// uma triangular superior e os autovetores saem dela como na Iteração QR. Precisa de
// autovalores reais.
EigenDecomposition eigen_householder_qr(const Matrix *a, double tol, int max_iter);

// ---------------------------------------------------------------------------
// Relatório dos métodos de autovalores/autovetores em matrizes aleatórias: a potência e a
// potência inversa usam uma simétrica A; os métodos completos, uma não simétrica
// G = X·Λ·X⁻¹ com os mesmos autovalores
// ---------------------------------------------------------------------------

#define SEED 42u          // semente do rand(): o relatório é reproduzível
#define VALUE_MIN (-10.0) // autovalores (ou elementos) uniformes em [VALUE_MIN, VALUE_MAX]
#define VALUE_MAX 10.0
#define TOL 1e-10         // tolerância dos critérios de parada
#define MAX_ITER 20000    // limite de iterações (potência, potência inversa, QR, Householder+QR)
#define MAX_SWEEPS 100    // limite de varreduras do Jacobi

#define MAX_SIZES 32

#define REPORT_FILE "relatório.txt" // arquivo onde o relatório é gravado

#define N_FULL 3               // métodos que calculam todos os autopares
#define N_METHODS (N_FULL + 2) // + potência e potência inversa

// Uma linha do resumo final.
typedef struct
{
    const char *name;
    bool ok; // o método rodou (false: erro de alocação ou matriz inválida)
    bool converged;
    int iterations;
    double ms;
    double error;     // maior |λ − λ_ref| (exato ou Householder, conforme a geração)
    double vec_error; // maior ‖v − v_ref‖
    double residual;  // maior ‖A·v − λ·v‖
} Row;

typedef struct
{
    char label[32]; // primeira coluna do resumo: "3x3", "4x4 zero"...
    Row rows[N_METHODS];
} CaseSummary;

// Como as matrizes de teste são geradas.
typedef enum
{
    GEN_FROM_EIGEN, // sorteia autovetores e autovalores e monta A = Q·Λ·Qᵀ (autopares exatos)
    GEN_DIRECT,     // sorteia os elementos de A; a referência é o Householder
} Generation;

// Lê os argumentos: tamanhos (padrão 3, 5 e 10; até MAX_SIZES) em sizes e, com
// --direta (ou -d), gen = GEN_DIRECT (padrão GEN_FROM_EIGEN). Retorna quantos tamanhos
// foram lidos, ou 0 se algum argumento for inválido.
size_t parse_args(int argc, char **argv, size_t *sizes, Generation *gen);

// Imprime o cabeçalho do relatório (parâmetros e critérios).
void print_report_header(Generation gen);

// Gera a simétrica A (n×n, conforme gen) e a não simétrica G com os mesmos autovalores,
// roda todos os métodos, compara com os autopares de referência e imprime o relatório. Preenche summary; retorna false se a
// matriz (ou a referência) não puder ser gerada.
bool run_case(size_t n, Generation gen, CaseSummary *summary);

// Casos especiais: autovalores escolhidos (zero, repetidos, módulos iguais...) que levam
// os métodos a situações de exceção. A = Q·Λ·Qᵀ com Q ortogonal aleatória e G = X·Λ·X⁻¹.
#define N_SPECIAL 4 // quantidade de casos especiais
#define SPECIAL_N 4 // tamanho das matrizes dos casos especiais

// Roda o caso especial de índice index (0 a N_SPECIAL − 1), como run_case.
bool run_special_case(size_t index, CaseSummary *summary);

// Imprime a tabela de resumo de todos os casos.
void print_summary(const CaseSummary *cases, size_t count);
