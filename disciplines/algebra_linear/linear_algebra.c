// linear_algebra.c
#include "linear_algebra.h"

#include <float.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

// ---------------------------------------------------------------------------
// Criação e destruição
// ---------------------------------------------------------------------------

Matrix *matrix_create(size_t rows, size_t cols)
{
    if (rows == 0 || cols == 0 || rows > SIZE_MAX / cols)
        return NULL;

    Matrix *m = malloc(sizeof *m);
    if (!m)
        return NULL;

    m->data = calloc(rows * cols, sizeof *m->data);
    if (!m->data)
    {
        free(m);
        return NULL;
    }

    m->rows = rows;
    m->cols = cols;
    return m;
}

Matrix *matrix_identity(size_t n)
{
    Matrix *m = matrix_create(n, n);
    if (!m)
        return NULL;

    for (size_t i = 0; i < n; ++i)
        matrix_set(m, i, i, 1.0);
    return m;
}

Matrix *matrix_copy(const Matrix *m)
{
    Matrix *c = matrix_create(m->rows, m->cols);
    if (!c)
        return NULL;

    memcpy(c->data, m->data, m->rows * m->cols * sizeof *m->data);
    return c;
}

void matrix_destroy(Matrix *m)
{
    if (!m)
        return;
    free(m->data);
    free(m);
}

// ---------------------------------------------------------------------------
// Preenchimento e geradores aleatórios
// ---------------------------------------------------------------------------

double random_uniform(double lo, double hi)
{
    return lo + (hi - lo) * ((double)rand() / (double)RAND_MAX);
}

void matrix_fill_random(Matrix *m, double lo, double hi)
{
    for (size_t k = 0; k < m->rows * m->cols; ++k)
        m->data[k] = random_uniform(lo, hi);
}

Matrix *matrix_random_diagonal(size_t n, double lo, double hi)
{
    Matrix *m = matrix_create(n, n);
    if (!m)
        return NULL;

    for (size_t i = 0; i < n; ++i)
        matrix_set(m, i, i, random_uniform(lo, hi));
    return m;
}

Matrix *matrix_random_upper_triangular(size_t n, double lo, double hi)
{
    Matrix *m = matrix_create(n, n);
    if (!m)
        return NULL;

    for (size_t i = 0; i < n; ++i)
        for (size_t j = i; j < n; ++j)
            matrix_set(m, i, j, random_uniform(lo, hi));
    return m;
}

Matrix *matrix_random_lower_triangular(size_t n, double lo, double hi)
{
    Matrix *m = matrix_create(n, n);
    if (!m)
        return NULL;

    for (size_t i = 0; i < n; ++i)
        for (size_t j = 0; j <= i; ++j)
            matrix_set(m, i, j, random_uniform(lo, hi));
    return m;
}

Matrix *matrix_random_symmetric(size_t n, double lo, double hi)
{
    Matrix *m = matrix_create(n, n);
    if (!m)
        return NULL;

    for (size_t i = 0; i < n; ++i)
        for (size_t j = i; j < n; ++j)
        {
            const double v = random_uniform(lo, hi);
            matrix_set(m, i, j, v);
            matrix_set(m, j, i, v);
        }
    return m;
}

// Produto interno das colunas a e b de m.
static double column_dot(const Matrix *m, size_t a, size_t b)
{
    double s = 0.0;
    for (size_t i = 0; i < m->rows; ++i)
        s += matrix_get(m, i, a) * matrix_get(m, i, b);
    return s;
}

// Subtrai da coluna j sua projeção sobre a coluna k (supõe a coluna k unitária).
static void column_remove_projection(Matrix *m, size_t j, size_t k)
{
    const double p = column_dot(m, j, k);
    for (size_t i = 0; i < m->rows; ++i)
        *matrix_at(m, i, j) -= p * matrix_get(m, i, k);
}

Matrix *matrix_random_orthogonal(size_t n)
{
    Matrix *q = matrix_create(n, n);
    if (!q)
        return NULL;

    matrix_fill_random(q, -1.0, 1.0);

    for (size_t j = 0; j < n; ++j)
    {
        double norm = 0.0;

        // Uma coluna aleatória é quase sempre linearmente independente das anteriores;
        // se cair (quase) no espaço delas, sorteia de novo.
        do
        {
            // Duas passadas de Gram-Schmidt modificado ("twice is enough") para
            // manter a ortogonalidade perto da precisão de máquina.
            for (int pass = 0; pass < 2; ++pass)
                for (size_t k = 0; k < j; ++k)
                    column_remove_projection(q, j, k);

            norm = sqrt(column_dot(q, j, j));

            if (norm < 1e-8)
                for (size_t i = 0; i < n; ++i)
                    matrix_set(q, i, j, random_uniform(-1.0, 1.0));
        } while (norm < 1e-8);

        for (size_t i = 0; i < n; ++i)
            *matrix_at(q, i, j) /= norm;
    }

    return q;
}

Matrix *matrix_symmetric_from_eigen(const Matrix *q, const double *values)
{
    const size_t n = q->rows;
    Matrix *a = matrix_create(n, n);
    if (!a)
        return NULL;

    // a(i, j) = Σₖ q(i, k)·λₖ·q(j, k)
    for (size_t i = 0; i < n; ++i)
        for (size_t j = i; j < n; ++j)
        {
            double s = 0.0;
            for (size_t k = 0; k < n; ++k)
                s += matrix_get(q, i, k) * values[k] * matrix_get(q, j, k);
            matrix_set(a, i, j, s);
            matrix_set(a, j, i, s);
        }
    return a;
}

Matrix *matrix_from_eigen(const Matrix *x, const double *values)
{
    Matrix *x_inv = matrix_inverse_general(x);
    if (!x_inv)
        return NULL;

    // X·Λ: multiplica cada coluna k de X por λₖ.
    Matrix *xl = matrix_copy(x);
    if (!xl)
    {
        matrix_destroy(x_inv);
        return NULL;
    }
    for (size_t i = 0; i < xl->rows; ++i)
        for (size_t k = 0; k < xl->cols; ++k)
            *matrix_at(xl, i, k) *= values[k];

    Matrix *a = matrix_multiply(xl, x_inv); // A = X·Λ·X⁻¹
    matrix_destroy(xl);
    matrix_destroy(x_inv);
    return a;
}

// Sorteia n autovalores uniformes em [lo, hi], em ordem crescente (inserção).
static void random_sorted_values(double *values, size_t n, double lo, double hi)
{
    for (size_t i = 0; i < n; ++i)
    {
        const double x = random_uniform(lo, hi);
        size_t k = i;
        for (; k > 0 && values[k - 1] > x; --k)
            values[k] = values[k - 1];
        values[k] = x;
    }
}

// Deixa cada coluna unitária.
static void normalize_columns(Matrix *m)
{
    for (size_t j = 0; j < m->cols; ++j)
    {
        double norm = 0.0;
        for (size_t i = 0; i < m->rows; ++i)
            norm += matrix_get(m, i, j) * matrix_get(m, i, j);
        norm = sqrt(norm);
        if (norm > 0.0)
            for (size_t i = 0; i < m->rows; ++i)
                *matrix_at(m, i, j) /= norm;
    }
}

// Deixa a componente de maior módulo de cada coluna positiva: a mesma convenção de sinal
// dos métodos de autovalor.
static void fix_column_signs(Matrix *m)
{
    for (size_t j = 0; j < m->cols; ++j)
    {
        size_t k = 0;
        for (size_t i = 1; i < m->rows; ++i)
            if (fabs(matrix_get(m, i, j)) > fabs(matrix_get(m, k, j)))
                k = i;
        if (matrix_get(m, k, j) < 0.0)
            for (size_t i = 0; i < m->rows; ++i)
                matrix_set(m, i, j, -matrix_get(m, i, j));
    }
}

Matrix *matrix_random_symmetric_from_eigen(size_t n, double lo, double hi, double *values,
                                           Matrix **vectors)
{
    // Autovetores: as colunas de uma ortogonal aleatória.
    Matrix *q = matrix_random_orthogonal(n);
    if (!q)
        return NULL;

    random_sorted_values(values, n, lo, hi);
    fix_column_signs(q); // as colunas de Q já são unitárias

    Matrix *a = matrix_symmetric_from_eigen(q, values);
    if (!a)
    {
        matrix_destroy(q);
        return NULL;
    }

    *vectors = q;
    return a;
}

Matrix *matrix_random_from_eigen(size_t n, double lo, double hi, double *values,
                                 Matrix **vectors)
{
    // Autovetores: as colunas de uma matriz aleatória qualquer (quase sempre inversível).
    Matrix *x = matrix_create(n, n);
    if (!x)
        return NULL;
    matrix_fill_random(x, -1.0, 1.0);

    random_sorted_values(values, n, lo, hi);
    normalize_columns(x);
    fix_column_signs(x);

    Matrix *a = matrix_from_eigen(x, values);
    if (!a)
    {
        matrix_destroy(x);
        return NULL;
    }

    *vectors = x;
    return a;
}

// ---------------------------------------------------------------------------
// Verificações
// ---------------------------------------------------------------------------

bool matrix_is_square(const Matrix *m)
{
    return m->rows == m->cols;
}

bool matrix_is_diagonal(const Matrix *m, double tol)
{
    for (size_t i = 0; i < m->rows; ++i)
        for (size_t j = 0; j < m->cols; ++j)
            if (i != j && fabs(matrix_get(m, i, j)) > tol)
                return false;
    return true;
}

bool matrix_is_upper_triangular(const Matrix *m, double tol)
{
    for (size_t i = 1; i < m->rows; ++i)
        for (size_t j = 0; j < i && j < m->cols; ++j)
            if (fabs(matrix_get(m, i, j)) > tol)
                return false;
    return true;
}

bool matrix_is_lower_triangular(const Matrix *m, double tol)
{
    for (size_t i = 0; i < m->rows; ++i)
        for (size_t j = i + 1; j < m->cols; ++j)
            if (fabs(matrix_get(m, i, j)) > tol)
                return false;
    return true;
}

bool matrix_is_symmetric(const Matrix *m, double tol)
{
    if (!matrix_is_square(m))
        return false;

    for (size_t i = 0; i < m->rows; ++i)
        for (size_t j = i + 1; j < m->cols; ++j)
            if (fabs(matrix_get(m, i, j) - matrix_get(m, j, i)) > tol)
                return false;
    return true;
}

bool matrix_is_orthogonal(const Matrix *m, double tol)
{
    if (!matrix_is_square(m))
        return false;

    // (QᵀQ)(a, b) é o produto interno das colunas a e b; deve ser δ(a, b).
    for (size_t a = 0; a < m->cols; ++a)
        for (size_t b = a; b < m->cols; ++b)
        {
            const double expected = (a == b) ? 1.0 : 0.0;
            if (fabs(column_dot(m, a, b) - expected) > tol)
                return false;
        }
    return true;
}

// ---------------------------------------------------------------------------
// Operações básicas
// ---------------------------------------------------------------------------

Matrix *matrix_transpose(const Matrix *m)
{
    Matrix *t = matrix_create(m->cols, m->rows);
    if (!t)
        return NULL;

    for (size_t i = 0; i < m->rows; ++i)
        for (size_t j = 0; j < m->cols; ++j)
            matrix_set(t, j, i, matrix_get(m, i, j));
    return t;
}

Matrix *matrix_multiply(const Matrix *a, const Matrix *b)
{
    if (a->cols != b->rows)
        return NULL;

    Matrix *c = matrix_create(a->rows, b->cols);
    if (!c)
        return NULL;

    // Ordem i-k-j: percorre b e c por linha (acesso contíguo).
    for (size_t i = 0; i < a->rows; ++i)
        for (size_t k = 0; k < a->cols; ++k)
        {
            const double aik = matrix_get(a, i, k);
            for (size_t j = 0; j < b->cols; ++j)
                *matrix_at(c, i, j) += aik * matrix_get(b, k, j);
        }
    return c;
}

void matrix_mul_vec(const Matrix *m, const double *x, double *y)
{
    for (size_t i = 0; i < m->rows; ++i)
    {
        double s = 0.0;
        for (size_t j = 0; j < m->cols; ++j)
            s += matrix_get(m, i, j) * x[j];
        y[i] = s;
    }
}

double matrix_frobenius_norm(const Matrix *m)
{
    double s = 0.0;
    for (size_t k = 0; k < m->rows * m->cols; ++k)
        s += m->data[k] * m->data[k];
    return sqrt(s);
}

void matrix_print(const Matrix *m, const char *name)
{
    printf("%s (%zux%zu):\n", name ? name : "", m->rows, m->cols);
    for (size_t i = 0; i < m->rows; ++i)
    {
        printf("  [");
        for (size_t j = 0; j < m->cols; ++j)
            printf(" %10.5f", matrix_get(m, i, j));
        printf(" ]\n");
    }
}

// --- vetores (uso interno) ---

static double vec_dot(const double *a, const double *b, size_t n)
{
    double s = 0.0;
    for (size_t i = 0; i < n; ++i)
        s += a[i] * b[i];
    return s;
}

static double vec_norm(const double *v, size_t n)
{
    return sqrt(vec_dot(v, v, n));
}

// Normaliza v. Retorna false se v for nulo.
static bool vec_normalize(double *v, size_t n)
{
    const double norm = vec_norm(v, n);
    if (norm == 0.0)
        return false;
    for (size_t i = 0; i < n; ++i)
        v[i] /= norm;
    return true;
}

// Fixa o sinal (componente de maior módulo positiva) para resultados comparáveis.
static void vec_fix_sign(double *v, size_t n)
{
    size_t k = 0;
    for (size_t i = 1; i < n; ++i)
        if (fabs(v[i]) > fabs(v[k]))
            k = i;
    if (v[k] < 0.0)
        for (size_t i = 0; i < n; ++i)
            v[i] = -v[i];
}

// Maior |a(i, j)|, base das tolerâncias de singularidade.
static double max_abs(const Matrix *m)
{
    double r = 0.0;
    for (size_t k = 0; k < m->rows * m->cols; ++k)
        r = fmax(r, fabs(m->data[k]));
    return r;
}

// Pivôs com módulo até este valor são tratados como zero (matriz singular).
static double singular_threshold(const Matrix *m)
{
    return (double)m->rows * DBL_EPSILON * max_abs(m);
}

// ---------------------------------------------------------------------------
// Fatorações
// ---------------------------------------------------------------------------

// Constrói em v (tamanho len) o vetor unitário de Householder que leva x em
// (alpha, 0, ..., 0), com alpha = −sinal(x₀)·‖x‖ (evita cancelamento).
// Retorna false se x já é nulo (nada a refletir).
static bool householder_vector(const double *x, double *v, size_t len)
{
    const double norm = vec_norm(x, len);
    if (norm == 0.0)
        return false;

    const double alpha = (x[0] >= 0.0) ? -norm : norm;
    for (size_t i = 0; i < len; ++i)
        v[i] = x[i];
    v[0] -= alpha;
    return vec_normalize(v, len);
}

// H = I − 2·v·vᵀ atuando nas linhas first..first+len−1 de m (m ← H·m).
static void householder_apply_rows(Matrix *m, const double *v, size_t first, size_t len)
{
    for (size_t j = 0; j < m->cols; ++j)
    {
        double s = 0.0;
        for (size_t i = 0; i < len; ++i)
            s += v[i] * matrix_get(m, first + i, j);
        for (size_t i = 0; i < len; ++i)
            *matrix_at(m, first + i, j) -= 2.0 * v[i] * s;
    }
}

// H atuando nas colunas first..first+len−1 de m (m ← m·H).
static void householder_apply_cols(Matrix *m, const double *v, size_t first, size_t len)
{
    for (size_t i = 0; i < m->rows; ++i)
    {
        double s = 0.0;
        for (size_t j = 0; j < len; ++j)
            s += v[j] * matrix_get(m, i, first + j);
        for (size_t j = 0; j < len; ++j)
            *matrix_at(m, i, first + j) -= 2.0 * v[j] * s;
    }
}

bool matrix_qr(const Matrix *a, Matrix **q_out, Matrix **r_out)
{
    const size_t m = a->rows, n = a->cols;
    Matrix *q = matrix_identity(m);
    Matrix *r = matrix_copy(a);
    double *x = malloc(m * sizeof *x);
    double *v = malloc(m * sizeof *v);

    if (!q || !r || !x || !v)
    {
        matrix_destroy(q);
        matrix_destroy(r);
        free(x);
        free(v);
        return false;
    }

    // Hₖ···H₀·A = R  ⇒  A = (H₀···Hₖ)·R = Q·R.
    const size_t steps = (m - 1 < n) ? m - 1 : n;
    for (size_t k = 0; k < steps; ++k)
    {
        const size_t len = m - k;
        for (size_t i = 0; i < len; ++i)
            x[i] = matrix_get(r, k + i, k);

        if (!householder_vector(x, v, len))
            continue;

        householder_apply_rows(r, v, k, len);
        householder_apply_cols(q, v, k, len);

        // Abaixo da diagonal sobra só erro de arredondamento.
        for (size_t i = k + 1; i < m; ++i)
            matrix_set(r, i, k, 0.0);
    }

    free(x);
    free(v);
    *q_out = q;
    *r_out = r;
    return true;
}

bool matrix_hessenberg(const Matrix *a, Matrix **q_out, Matrix **t_out)
{
    if (!matrix_is_square(a))
        return false;

    const size_t n = a->rows;
    Matrix *q = matrix_identity(n);
    Matrix *t = matrix_copy(a);
    double *x = malloc(n * sizeof *x);
    double *v = malloc(n * sizeof *v);

    if (!q || !t || !x || !v)
    {
        matrix_destroy(q);
        matrix_destroy(t);
        free(x);
        free(v);
        return false;
    }

    // Para cada coluna k, zera t(k+2.., k) com Hₖ atuando nas linhas/colunas k+1..n−1.
    // A semelhança t ← Hₖ·t·Hₖ preserva os autovalores (e a simetria, se houver).
    for (size_t k = 0; k + 2 < n; ++k)
    {
        const size_t first = k + 1, len = n - first;
        for (size_t i = 0; i < len; ++i)
            x[i] = matrix_get(t, first + i, k);

        if (!householder_vector(x, v, len))
            continue;

        householder_apply_rows(t, v, first, len);
        householder_apply_cols(t, v, first, len);
        householder_apply_cols(q, v, first, len);
    }

    // Abaixo da subdiagonal sobra só erro de arredondamento.
    for (size_t i = 2; i < n; ++i)
        for (size_t j = 0; j + 1 < i; ++j)
            matrix_set(t, i, j, 0.0);

    free(x);
    free(v);
    *q_out = q;
    *t_out = t;
    return true;
}

bool matrix_tridiagonalize(const Matrix *a, Matrix **q_out, Matrix **t_out)
{
    if (!matrix_hessenberg(a, q_out, t_out))
        return false;

    // Numa simétrica a Hessenberg é tridiagonal: restaura a simetria exata.
    Matrix *t = *t_out;
    for (size_t i = 1; i < t->rows; ++i)
        for (size_t j = 0; j < i; ++j)
            matrix_set(t, j, i, matrix_get(t, i, j));
    return true;
}

// LU com pivoteamento parcial: P·A = L·U, guardados juntos em lu (L com diagonal
// unitária implícita, abaixo da diagonal; U na diagonal e acima). perm[i] é a linha
// de A que foi para a posição i.
typedef struct
{
    Matrix *lu;
    size_t *perm;
} LU;

static void lu_destroy(LU *f)
{
    matrix_destroy(f->lu);
    free(f->perm);
    f->lu = NULL;
    f->perm = NULL;
}

// Retorna false se A for singular (ou faltar memória).
static bool lu_factor(const Matrix *a, LU *f)
{
    const size_t n = a->rows;
    f->lu = matrix_copy(a);
    f->perm = malloc(n * sizeof *f->perm);
    if (!f->lu || !f->perm)
    {
        lu_destroy(f);
        return false;
    }

    const double eps = singular_threshold(a);
    Matrix *m = f->lu;

    for (size_t i = 0; i < n; ++i)
        f->perm[i] = i;

    for (size_t k = 0; k < n; ++k)
    {
        // Pivô: maior |m(i, k)| na coluna, para limitar o crescimento dos multiplicadores.
        size_t p = k;
        for (size_t i = k + 1; i < n; ++i)
            if (fabs(matrix_get(m, i, k)) > fabs(matrix_get(m, p, k)))
                p = i;

        if (fabs(matrix_get(m, p, k)) <= eps)
        {
            lu_destroy(f);
            return false;
        }

        if (p != k)
        {
            for (size_t j = 0; j < n; ++j)
            {
                const double tmp = matrix_get(m, k, j);
                matrix_set(m, k, j, matrix_get(m, p, j));
                matrix_set(m, p, j, tmp);
            }
            const size_t tp = f->perm[k];
            f->perm[k] = f->perm[p];
            f->perm[p] = tp;
        }

        const double pivot = matrix_get(m, k, k);
        for (size_t i = k + 1; i < n; ++i)
        {
            const double l = matrix_get(m, i, k) / pivot;
            matrix_set(m, i, k, l);
            for (size_t j = k + 1; j < n; ++j)
                *matrix_at(m, i, j) -= l * matrix_get(m, k, j);
        }
    }
    return true;
}

// Resolve A·x = b com a fatoração: L·y = P·b, depois U·x = y.
static void lu_solve(const LU *f, const double *b, double *x)
{
    const Matrix *m = f->lu;
    const size_t n = m->rows;

    for (size_t i = 0; i < n; ++i)
    {
        double s = b[f->perm[i]];
        for (size_t k = 0; k < i; ++k)
            s -= matrix_get(m, i, k) * x[k];
        x[i] = s;
    }
    for (size_t i = n; i-- > 0;)
    {
        double s = x[i];
        for (size_t k = i + 1; k < n; ++k)
            s -= matrix_get(m, i, k) * x[k];
        x[i] = s / matrix_get(m, i, i);
    }
}

// ---------------------------------------------------------------------------
// Inversa
// ---------------------------------------------------------------------------

Matrix *matrix_inverse_diagonal(const Matrix *m)
{
    const size_t n = m->rows;
    const double eps = singular_threshold(m);

    Matrix *inv = matrix_create(n, n);
    if (!inv)
        return NULL;

    for (size_t i = 0; i < n; ++i)
    {
        const double d = matrix_get(m, i, i);
        if (fabs(d) <= eps)
        {
            matrix_destroy(inv);
            return NULL;
        }
        matrix_set(inv, i, i, 1.0 / d);
    }
    return inv;
}

Matrix *matrix_inverse_orthogonal(const Matrix *m)
{
    return matrix_transpose(m);
}

Matrix *matrix_inverse_upper_triangular(const Matrix *m)
{
    const size_t n = m->rows;
    const double eps = singular_threshold(m);

    for (size_t i = 0; i < n; ++i)
        if (fabs(matrix_get(m, i, i)) <= eps)
            return NULL;

    Matrix *inv = matrix_create(n, n);
    if (!inv)
        return NULL;

    // A inversa também é triangular superior. Coluna j: resolve U·x = eⱼ só nas
    // linhas 0..j (as demais são zero), por substituição regressiva.
    for (size_t j = 0; j < n; ++j)
        for (size_t i = j + 1; i-- > 0;)
        {
            double s = (i == j) ? 1.0 : 0.0;
            for (size_t k = i + 1; k <= j; ++k)
                s -= matrix_get(m, i, k) * matrix_get(inv, k, j);
            matrix_set(inv, i, j, s / matrix_get(m, i, i));
        }
    return inv;
}

Matrix *matrix_inverse_lower_triangular(const Matrix *m)
{
    const size_t n = m->rows;
    const double eps = singular_threshold(m);

    for (size_t i = 0; i < n; ++i)
        if (fabs(matrix_get(m, i, i)) <= eps)
            return NULL;

    Matrix *inv = matrix_create(n, n);
    if (!inv)
        return NULL;

    // A inversa também é triangular inferior. Coluna j: resolve L·x = eⱼ só nas
    // linhas j..n−1, por substituição progressiva.
    for (size_t j = 0; j < n; ++j)
        for (size_t i = j; i < n; ++i)
        {
            double s = (i == j) ? 1.0 : 0.0;
            for (size_t k = j; k < i; ++k)
                s -= matrix_get(m, i, k) * matrix_get(inv, k, j);
            matrix_set(inv, i, j, s / matrix_get(m, i, i));
        }
    return inv;
}

Matrix *matrix_inverse_spd(const Matrix *m)
{
    const size_t n = m->rows;
    const double eps = singular_threshold(m);

    // Cholesky: m = L·Lᵀ. Um pivô ≤ 0 indica que m não é definida positiva.
    Matrix *l = matrix_create(n, n);
    if (!l)
        return NULL;

    for (size_t j = 0; j < n; ++j)
    {
        double d = matrix_get(m, j, j);
        for (size_t k = 0; k < j; ++k)
            d -= matrix_get(l, j, k) * matrix_get(l, j, k);

        if (d <= eps)
        {
            matrix_destroy(l);
            return NULL;
        }

        const double ljj = sqrt(d);
        matrix_set(l, j, j, ljj);

        for (size_t i = j + 1; i < n; ++i)
        {
            double s = matrix_get(m, i, j);
            for (size_t k = 0; k < j; ++k)
                s -= matrix_get(l, i, k) * matrix_get(l, j, k);
            matrix_set(l, i, j, s / ljj);
        }
    }

    // m⁻¹ = (L·Lᵀ)⁻¹ = L⁻ᵀ·L⁻¹, reaproveitando a inversa triangular.
    Matrix *linv = matrix_inverse_lower_triangular(l);
    Matrix *linv_t = linv ? matrix_transpose(linv) : NULL;
    Matrix *inv = linv_t ? matrix_multiply(linv_t, linv) : NULL;

    matrix_destroy(l);
    matrix_destroy(linv);
    matrix_destroy(linv_t);
    if (!inv)
        return NULL;

    // Simetria exata (o produto acumula arredondamentos diferentes em (i, j) e (j, i)).
    for (size_t i = 0; i < n; ++i)
        for (size_t j = 0; j < i; ++j)
        {
            const double avg = 0.5 * (matrix_get(inv, i, j) + matrix_get(inv, j, i));
            matrix_set(inv, i, j, avg);
            matrix_set(inv, j, i, avg);
        }
    return inv;
}

Matrix *matrix_inverse_general(const Matrix *m)
{
    const size_t n = m->rows;
    LU f;
    if (!lu_factor(m, &f))
        return NULL;

    Matrix *inv = matrix_create(n, n);
    double *e = calloc(n, sizeof *e);
    double *x = malloc(n * sizeof *x);

    if (inv && e && x)
    {
        for (size_t j = 0; j < n; ++j)
        {
            e[j] = 1.0;
            lu_solve(&f, e, x);
            e[j] = 0.0;
            for (size_t i = 0; i < n; ++i)
                matrix_set(inv, i, j, x[i]);
        }
    }
    else
    {
        matrix_destroy(inv);
        inv = NULL;
    }

    free(e);
    free(x);
    lu_destroy(&f);
    return inv;
}

Matrix *matrix_inverse(const Matrix *m, double tol)
{
    if (!matrix_is_square(m))
        return NULL;

    // Da estrutura mais barata para a mais cara. A diagonal vem antes das triangulares
    // porque toda diagonal também é triangular.
    if (matrix_is_diagonal(m, tol))
        return matrix_inverse_diagonal(m);
    if (matrix_is_upper_triangular(m, tol))
        return matrix_inverse_upper_triangular(m);
    if (matrix_is_lower_triangular(m, tol))
        return matrix_inverse_lower_triangular(m);
    if (matrix_is_orthogonal(m, tol))
        return matrix_inverse_orthogonal(m);

    if (matrix_is_symmetric(m, tol))
    {
        // Cholesky só funciona se for definida positiva; se não for, cai no caso geral.
        Matrix *inv = matrix_inverse_spd(m);
        if (inv)
            return inv;
    }

    return matrix_inverse_general(m);
}

// ---------------------------------------------------------------------------
// Autovalores e autovetores
// ---------------------------------------------------------------------------

void eigen_pair_destroy(EigenPair *p)
{
    free(p->vector);
    p->vector = NULL;
}

void eigen_decomposition_destroy(EigenDecomposition *d)
{
    free(d->values);
    matrix_destroy(d->vectors);
    d->values = NULL;
    d->vectors = NULL;
}

// ‖A·v − λ·v‖₂, usando work (tamanho n) como espaço auxiliar.
static double eigen_residual(const Matrix *a, double lambda, const double *v, double *work)
{
    const size_t n = a->rows;
    matrix_mul_vec(a, v, work);
    double s = 0.0;
    for (size_t i = 0; i < n; ++i)
    {
        const double r = work[i] - lambda * v[i];
        s += r * r;
    }
    return sqrt(s);
}

double eigen_decomposition_residual(const Matrix *a, const EigenDecomposition *d)
{
    const size_t n = d->n;
    double *v = malloc(n * sizeof *v);
    double *work = malloc(n * sizeof *work);
    double worst = INFINITY;

    if (v && work)
    {
        worst = 0.0;
        for (size_t j = 0; j < n; ++j)
        {
            for (size_t i = 0; i < n; ++i)
                v[i] = matrix_get(d->vectors, i, j);
            worst = fmax(worst, eigen_residual(a, d->values[j], v, work));
        }
    }

    free(v);
    free(work);
    return worst;
}

// --- potência e potência inversa ---

// Um passo do método: out = (operador)·in.
typedef void (*EigenStep)(const void *ctx, const double *in, double *out);

static void step_power(const void *ctx, const double *in, double *out)
{
    matrix_mul_vec((const Matrix *)ctx, in, out);
}

static void step_inverse_power(const void *ctx, const double *in, double *out)
{
    lu_solve((const LU *)ctx, in, out);
}

// Núcleo comum: v ← step(v)/‖step(v)‖ e λ = vᵀ·A·v (quociente de Rayleigh). O critério
// usa o resíduo, e não a variação de v, porque com λ < 0 o vetor troca de sinal a cada
// iteração e a variação nunca iria a zero.
static EigenPair eigen_iterate(const Matrix *a, const double *v0, double tol, int max_iter,
                               EigenStep step, const void *ctx)
{
    const size_t n = a->rows;
    EigenPair r = {.n = n};

    double *v = malloc(n * sizeof *v);
    double *w = malloc(n * sizeof *w);
    double *av = malloc(n * sizeof *av);
    if (!v || !w || !av)
        goto fail;

    for (size_t i = 0; i < n; ++i)
        v[i] = v0 ? v0[i] : 1.0;
    if (!vec_normalize(v, n))
        goto fail;

    for (r.iterations = 1; r.iterations <= max_iter; ++r.iterations)
    {
        step(ctx, v, w);

        // A·v = 0 só acontece na potência: v já é autovetor de λ = 0.
        if (vec_normalize(w, n))
        {
            double *tmp = v;
            v = w;
            w = tmp;
        }

        matrix_mul_vec(a, v, av);
        r.value = vec_dot(v, av, n);
        r.residual = eigen_residual(a, r.value, v, w);

        if (r.residual <= tol * fmax(1.0, fabs(r.value)))
        {
            r.converged = true;
            break;
        }
    }
    if (!r.converged)
        r.iterations = max_iter;

    vec_fix_sign(v, n);
    r.vector = v;
    free(w);
    free(av);
    return r;

fail:
    free(v);
    free(w);
    free(av);
    r.vector = NULL;
    return r;
}

EigenPair eigen_power(const Matrix *a, const double *v0, double tol, int max_iter)
{
    if (!matrix_is_square(a))
        return (EigenPair){0};
    return eigen_iterate(a, v0, tol, max_iter, step_power, a);
}

EigenPair eigen_inverse_power(const Matrix *a, double shift, const double *v0, double tol,
                              int max_iter)
{
    if (!matrix_is_square(a))
        return (EigenPair){0};

    // Os autovalores de (A − σI)⁻¹ são 1/(λᵢ − σ): o dominante é o λ mais próximo de σ.
    Matrix *s = matrix_copy(a);
    if (!s)
        return (EigenPair){0};
    for (size_t i = 0; i < s->rows; ++i)
        *matrix_at(s, i, i) -= shift;

    LU f;
    const bool ok = lu_factor(s, &f);
    matrix_destroy(s);
    if (!ok)
        return (EigenPair){0};

    EigenPair r = eigen_iterate(a, v0, tol, max_iter, step_inverse_power, &f);
    lu_destroy(&f);
    return r;
}

// --- métodos para todos os autopares ---

// Monta o resultado a partir da matriz diagonalizada d e dos vetores v (assume a posse
// de v): autovalores = diagonal de d, ordenados de forma crescente junto com as colunas.
static EigenDecomposition decomposition_from(const Matrix *d, Matrix *v, int iterations,
                                             bool converged)
{
    const size_t n = d->rows;
    EigenDecomposition r = {.n = n, .iterations = iterations, .converged = converged};

    r.values = malloc(n * sizeof *r.values);
    if (!r.values)
    {
        matrix_destroy(v);
        return (EigenDecomposition){0};
    }
    for (size_t i = 0; i < n; ++i)
        r.values[i] = matrix_get(d, i, i);

    // Ordenação por seleção trocando também as colunas de v.
    for (size_t i = 0; i < n; ++i)
    {
        size_t k = i;
        for (size_t j = i + 1; j < n; ++j)
            if (r.values[j] < r.values[k])
                k = j;
        if (k == i)
            continue;

        const double tv = r.values[i];
        r.values[i] = r.values[k];
        r.values[k] = tv;
        for (size_t row = 0; row < n; ++row)
        {
            const double t = matrix_get(v, row, i);
            matrix_set(v, row, i, matrix_get(v, row, k));
            matrix_set(v, row, k, t);
        }
    }

    // Sinal fixo de cada autovetor (coluna).
    for (size_t j = 0; j < n; ++j)
    {
        size_t k = 0;
        for (size_t i = 1; i < n; ++i)
            if (fabs(matrix_get(v, i, j)) > fabs(matrix_get(v, k, j)))
                k = i;
        if (matrix_get(v, k, j) < 0.0)
            for (size_t i = 0; i < n; ++i)
                matrix_set(v, i, j, -matrix_get(v, i, j));
    }

    r.vectors = v;
    return r;
}

// Raiz da soma dos quadrados abaixo da diagonal.
static double lower_norm(const Matrix *m)
{
    double s = 0.0;
    for (size_t i = 1; i < m->rows; ++i)
        for (size_t j = 0; j < i; ++j)
            s += matrix_get(m, i, j) * matrix_get(m, i, j);
    return sqrt(s);
}

// Autovetores de uma triangular superior t: a coluna k resolve (T − tₖₖ·I)·y = 0 com
// yₖ = 1 e yⱼ = 0 para j > k (substituição regressiva). Quando tᵢᵢ ≈ tₖₖ (autovalor
// repetido) a equação não determina yᵢ, e yᵢ = 0 é uma escolha válida.
static Matrix *triangular_eigenvectors(const Matrix *t)
{
    const size_t n = t->rows;
    const double small = 1e-8 * fmax(1.0, matrix_frobenius_norm(t));
    Matrix *y = matrix_create(n, n);
    if (!y)
        return NULL;

    for (size_t k = 0; k < n; ++k)
    {
        matrix_set(y, k, k, 1.0);
        for (size_t i = k; i-- > 0;)
        {
            double s = 0.0;
            for (size_t j = i + 1; j <= k; ++j)
                s += matrix_get(t, i, j) * matrix_get(y, j, k);
            const double d = matrix_get(t, i, i) - matrix_get(t, k, k);
            matrix_set(y, i, k, fabs(d) <= small ? 0.0 : -s / d);
        }
    }
    return y;
}

EigenDecomposition eigen_qr_iteration(const Matrix *a, double tol, int max_iter)
{
    if (!matrix_is_square(a))
        return (EigenDecomposition){0};

    const double target = tol * fmax(1.0, matrix_frobenius_norm(a));
    Matrix *ak = matrix_copy(a);
    Matrix *v = matrix_identity(a->rows);
    if (!ak || !v)
        goto fail;

    // Aₖ₊₁ = Rₖ·Qₖ = Qₖᵀ·Aₖ·Qₖ é semelhante a Aₖ e tende a ficar triangular superior
    // (diagonal, se A for simétrica); o produto dos Qₖ acumula V, com A = V·T·Vᵀ.
    int it = 0;
    bool converged = lower_norm(ak) <= target;
    while (!converged && it < max_iter)
    {
        Matrix *q, *r;
        if (!matrix_qr(ak, &q, &r))
            goto fail;

        Matrix *next = matrix_multiply(r, q);
        Matrix *vq = matrix_multiply(v, q);
        matrix_destroy(q);
        matrix_destroy(r);
        if (!next || !vq)
        {
            matrix_destroy(next);
            matrix_destroy(vq);
            goto fail;
        }

        matrix_destroy(ak);
        matrix_destroy(v);
        ak = next;
        v = vq;

        ++it;
        converged = lower_norm(ak) <= target;
    }

    // Se T·y = λ·y, então A·(V·y) = λ·(V·y): os autovetores de A são V·y. Numa simétrica
    // T é diagonal, y = eₖ e os autovetores são as próprias colunas de V.
    Matrix *y = triangular_eigenvectors(ak);
    Matrix *x = y ? matrix_multiply(v, y) : NULL;
    matrix_destroy(y);
    if (!x)
        goto fail;
    matrix_destroy(v);
    normalize_columns(x);

    EigenDecomposition res = decomposition_from(ak, x, it, converged);
    matrix_destroy(ak);
    return res;

fail:
    matrix_destroy(ak);
    matrix_destroy(v);
    return (EigenDecomposition){0};
}

EigenDecomposition eigen_jacobi(const Matrix *a, double tol, int max_sweeps)
{
    if (!matrix_is_square(a))
        return (EigenDecomposition){0};

    const size_t n = a->rows;
    const double target = tol * fmax(1.0, matrix_frobenius_norm(a));
    Matrix *m = matrix_copy(a);
    Matrix *v = matrix_identity(n);
    if (!m || !v)
    {
        matrix_destroy(m);
        matrix_destroy(v);
        return (EigenDecomposition){0};
    }

    int sweep = 0;
    bool converged = lower_norm(m) <= target;
    while (!converged && sweep < max_sweeps)
    {
        for (size_t p = 0; p < n; ++p)
            for (size_t q = p + 1; q < n; ++q)
            {
                const double aqp = matrix_get(m, q, p);
                if (aqp == 0.0)
                    continue;

                // Bloco 2×2 [a b; c d] nas linhas/colunas p, q. A rotação J(p, q) cuja primeira
                // coluna (c, −s) é um autovetor real do bloco deixa-o triangular superior em
                // Jᵀ·A·J, zerando a(q, p). Usa-se sempre o MAIOR autovalor λ do bloco: a
                // diagonal vai ficando em ordem decrescente e todas as rotações levam à mesma
                // forma triangular. (Com o λ mais próximo de a, a menor rotação, o método
                // trava em matrizes não simétricas: rotações diferentes puxam para ordens
                // diferentes.)
                const double a2 = matrix_get(m, p, p), b2 = matrix_get(m, p, q);
                const double d2 = matrix_get(m, q, q);
                const double delta = 0.5 * (a2 - d2);
                const double disc = delta * delta + b2 * aqp;
                if (disc < 0.0)
                    continue; // autovalores complexos no bloco: não há rotação real

                // Autovetor (λ − d, c), com λ = (a + d)/2 + √disc, ou seja λ − d = δ + √disc.
                const double x = delta + sqrt(disc);
                const double r = hypot(x, aqp);
                const double c = x / r, s = -aqp / r;

                for (size_t k = 0; k < n; ++k) // A ← A·J
                {
                    const double akp = matrix_get(m, k, p), akq = matrix_get(m, k, q);
                    matrix_set(m, k, p, c * akp - s * akq);
                    matrix_set(m, k, q, s * akp + c * akq);
                }
                for (size_t k = 0; k < n; ++k) // A ← Jᵀ·A
                {
                    const double apk = matrix_get(m, p, k), aqk = matrix_get(m, q, k);
                    matrix_set(m, p, k, c * apk - s * aqk);
                    matrix_set(m, q, k, s * apk + c * aqk);
                }
                for (size_t k = 0; k < n; ++k) // V ← V·J
                {
                    const double vkp = matrix_get(v, k, p), vkq = matrix_get(v, k, q);
                    matrix_set(v, k, p, c * vkp - s * vkq);
                    matrix_set(v, k, q, s * vkp + c * vkq);
                }

                // O elemento zerado fica exatamente zero.
                matrix_set(m, q, p, 0.0);
            }

        ++sweep;
        converged = lower_norm(m) <= target;
    }

    // Como na Iteração QR: m é triangular superior, autovetores = V·(autovetores de m).
    Matrix *y = triangular_eigenvectors(m);
    Matrix *w = y ? matrix_multiply(v, y) : NULL;
    matrix_destroy(y);
    matrix_destroy(v);
    if (!w)
    {
        matrix_destroy(m);
        return (EigenDecomposition){0};
    }
    normalize_columns(w);

    EigenDecomposition res = decomposition_from(m, w, sweep, converged);
    matrix_destroy(m);
    return res;
}

// Rotação de Givens P = [c s; −s c] nas linhas/colunas k e k+1: t ← P·t·Pᵀ, v ← v·Pᵀ.
static void givens_similarity(Matrix *t, Matrix *v, size_t k, double c, double s)
{
    const size_t n = t->rows;
    for (size_t j = 0; j < n; ++j)
    {
        const double a = matrix_get(t, k, j), b = matrix_get(t, k + 1, j);
        matrix_set(t, k, j, c * a + s * b);
        matrix_set(t, k + 1, j, -s * a + c * b);
    }
    for (size_t i = 0; i < n; ++i)
    {
        const double a = matrix_get(t, i, k), b = matrix_get(t, i, k + 1);
        matrix_set(t, i, k, c * a + s * b);
        matrix_set(t, i, k + 1, -s * a + c * b);
    }
    for (size_t i = 0; i < n; ++i)
    {
        const double a = matrix_get(v, i, k), b = matrix_get(v, i, k + 1);
        matrix_set(v, i, k, c * a + s * b);
        matrix_set(v, i, k + 1, -s * a + c * b);
    }
}

// Um passo QR implícito com deslocamento de Wilkinson no bloco de Hessenberg [lo, hi].
// Equivale a H − μI = QR, H ← RQ + μI, mas sem formar Q: a primeira rotação vem da
// coluna deslocada e as seguintes "perseguem" o elemento abaixo da subdiagonal até sair
// do bloco.
static void hessenberg_qr_step(Matrix *t, Matrix *v, size_t lo, size_t hi)
{
    // Wilkinson: autovalor do bloco 2×2 [a b; c d] do canto mais próximo de d. Se os
    // autovalores do bloco forem complexos, usa μ = d.
    const double a = matrix_get(t, hi - 1, hi - 1);
    const double b = matrix_get(t, hi - 1, hi);
    const double c = matrix_get(t, hi, hi - 1);
    const double d = matrix_get(t, hi, hi);
    const double delta = 0.5 * (a - d);
    const double disc = delta * delta + b * c;
    const double sign = (delta >= 0.0) ? 1.0 : -1.0;
    const double mu = (disc < 0.0) ? d : d - b * c / (delta + sign * sqrt(disc));

    double x = matrix_get(t, lo, lo) - mu;
    double z = matrix_get(t, lo + 1, lo);

    for (size_t k = lo; k < hi; ++k)
    {
        const double r = hypot(x, z);
        const double cs = (r == 0.0) ? 1.0 : x / r;
        const double sn = (r == 0.0) ? 0.0 : z / r;

        givens_similarity(t, v, k, cs, sn);

        // A rotação k zerou o bulge t(k+1, k−1); deixa exatamente zero.
        if (k > lo)
            matrix_set(t, k + 1, k - 1, 0.0);

        // A rotação gera um novo bulge em t(k+2, k), eliminado pela rotação seguinte.
        if (k + 1 < hi)
        {
            x = matrix_get(t, k + 1, k);
            z = matrix_get(t, k + 2, k);
        }
    }
}

EigenDecomposition eigen_householder_qr(const Matrix *a, double tol, int max_iter)
{
    if (!matrix_is_square(a))
        return (EigenDecomposition){0};

    // 1) A = Q·H·Qᵀ com H de Hessenberg (tridiagonal, se A for simétrica): cada passo QR
    //    passa a custar O(n²) (O(n) na tridiagonal), e não uma fatoração QR completa O(n³).
    Matrix *v, *t;
    if (!matrix_hessenberg(a, &v, &t))
        return (EigenDecomposition){0};

    // 2) QR implícito com deflação: quando t(i, i−1) fica desprezível em relação aos
    //    vizinhos da diagonal, o problema se separa em dois blocos independentes. No fim
    //    t é triangular superior.
    const size_t n = a->rows;
    const double floor_tol = tol * fmax(1.0, matrix_frobenius_norm(a));
    int it = 0;
    size_t hi = n - 1;

    while (hi > 0 && it < max_iter)
    {
        const double sub = fabs(matrix_get(t, hi, hi - 1));
        const double diag = fabs(matrix_get(t, hi - 1, hi - 1)) + fabs(matrix_get(t, hi, hi));
        if (sub <= tol * diag || sub <= floor_tol)
        {
            matrix_set(t, hi, hi - 1, 0.0);
            --hi;
            continue;
        }

        // Início do bloco não reduzido que termina em hi.
        size_t lo = hi - 1;
        while (lo > 0)
        {
            const double e = fabs(matrix_get(t, lo, lo - 1));
            const double dd = fabs(matrix_get(t, lo - 1, lo - 1)) + fabs(matrix_get(t, lo, lo));
            if (e <= tol * dd || e <= floor_tol)
            {
                matrix_set(t, lo, lo - 1, 0.0);
                break;
            }
            --lo;
        }

        hessenberg_qr_step(t, v, lo, hi);
        ++it;
    }

    // Autovetores = V·(autovetores da triangular t), como na Iteração QR.
    Matrix *y = triangular_eigenvectors(t);
    Matrix *w = y ? matrix_multiply(v, y) : NULL;
    matrix_destroy(y);
    matrix_destroy(v);
    if (!w)
    {
        matrix_destroy(t);
        return (EigenDecomposition){0};
    }
    normalize_columns(w);

    EigenDecomposition res = decomposition_from(t, w, it, hi == 0);
    matrix_destroy(t);
    return res;
}

// ---------------------------------------------------------------------------
// Relatório
// ---------------------------------------------------------------------------

static const size_t DEFAULT_SIZES[] = {3, 5, 10};

typedef EigenDecomposition (*FullMethod)(const Matrix *a, double tol, int max_iter);

typedef struct
{
    const char *name;
    FullMethod run;
    int max_iter;
} FullMethodInfo;

static const FullMethodInfo FULL_METHODS[N_FULL] = {
    {"Iteracao QR", eigen_qr_iteration, MAX_ITER},
    {"Jacobi", eigen_jacobi, MAX_SWEEPS},
    {"Householder", eigen_householder_qr, MAX_ITER},
};
// ---------------------------------------------------------------------------
// Impressão
// ---------------------------------------------------------------------------

static void rule(char c)
{
    for (int i = 0; i < 100; ++i)
        putchar(c);
    putchar('\n');
}

// Escreve x em notação decimal (sem expoente) com a precisão máxima do
// double, 17 algarismos significativos, e corta os zeros à direita:
// 7.880e-10 vira 0.0000000007879510394774354.
#define DIGITS 17

static const char *decimal(double x, char *buf, size_t size)
{
    int places = 0;
    if (x != 0.0)
        places = DIGITS - 1 - (int)floor(log10(fabs(x)));
    if (places < 0)
        places = 0;
    snprintf(buf, size, "%.*f", places, x);

    // corta os zeros à direita (e o ponto, se sobrar só ele)
    if (strchr(buf, '.'))
    {
        size_t len = strlen(buf);
        while (buf[len - 1] == '0')
            buf[--len] = '\0';
        if (buf[len - 1] == '.')
            buf[--len] = '\0';
    }
    return buf;
}

static void print_values(const char *label, const double *v, size_t n)
{
    printf("  %-20s [", label);
    for (size_t i = 0; i < n; ++i)
        printf(" %12.6f", v[i]);
    printf(" ]\n");
}

static void print_matrix_indented(const Matrix *m)
{
    for (size_t i = 0; i < m->rows; ++i)
    {
        printf("    [");
        for (size_t j = 0; j < m->cols; ++j)
        {
            // Arredondamentos como -1e-17 apareceriam como "-0.00000".
            const double x = matrix_get(m, i, j);
            printf(" %9.5f", fabs(x) < 5e-6 ? 0.0 : x);
        }
        printf(" ]\n");
    }
}

static double elapsed_ms(clock_t start)
{
    return 1000.0 * (double)(clock() - start) / CLOCKS_PER_SEC;
}

// Lista cada autopar: λᵢ e a coluna i de V.
static void print_pairs(const double *values, const Matrix *v)
{
    const size_t n = v->rows;
    printf("  autopares (lambda_i, v_i):\n");
    for (size_t j = 0; j < n; ++j)
    {
        printf("    lambda_%-3zu = %14.8f   v_%-3zu = [", j + 1, values[j], j + 1);
        for (size_t i = 0; i < n; ++i)
            printf(" %9.5f", matrix_get(v, i, j));
        printf(" ]\n");
    }
}

// V⁻¹·A·V: deve ser diagonal com os autovalores na diagonal. Numa simétrica V é
// ortogonal e V⁻¹ = Vᵀ; aqui V pode ser qualquer matriz inversível.
static void print_diagonalized(const Matrix *a, const Matrix *v)
{
    Matrix *vi = matrix_inverse_general(v);
    Matrix *via = vi ? matrix_multiply(vi, a) : NULL;
    Matrix *d = via ? matrix_multiply(via, v) : NULL;

    if (d)
    {
        printf("  V^-1 A V (diagonalizada):\n");
        print_matrix_indented(d);
    }

    matrix_destroy(vi);
    matrix_destroy(via);
    matrix_destroy(d);
}

// ---------------------------------------------------------------------------
// Um caso n×n
// ---------------------------------------------------------------------------

// ‖v − s·q_j‖, com s = ±1 escolhido pelo sinal de vᵀ·q_j (o autovetor só é definido a
// menos do sinal).
static double vector_error(const double *v, const Matrix *q, size_t j)
{
    const size_t n = q->rows;
    double dot = 0.0;
    for (size_t i = 0; i < n; ++i)
        dot += v[i] * matrix_get(q, i, j);
    const double s = (dot >= 0.0) ? 1.0 : -1.0;

    double e = 0.0;
    for (size_t i = 0; i < n; ++i)
    {
        const double d = v[i] - s * matrix_get(q, i, j);
        e += d * d;
    }
    return sqrt(e);
}

static void report_full(const Matrix *a, const FullMethodInfo *m, const EigenDecomposition *d,
                        const double *exact, const Matrix *q, const char *ref, double ms,
                        Row *row)
{
    const size_t n = a->rows;
    *row = (Row){.name = m->name, .ms = ms};

    printf("\n  >> %s\n", m->name);
    if (!d->values)
    {
        printf("  ERRO: o metodo nao pode ser aplicado\n");
        return;
    }

    row->ok = true;
    row->converged = d->converged;
    row->iterations = d->iterations;
    row->residual = eigen_decomposition_residual(a, d);
    row->error = 0.0;
    row->vec_error = 0.0;
    double *col = malloc(n * sizeof *col);
    for (size_t j = 0; j < n; ++j)
    {
        row->error = fmax(row->error, fabs(d->values[j] - exact[j]));
        if (col)
        {
            for (size_t i = 0; i < n; ++i)
                col[i] = matrix_get(d->vectors, i, j);
            row->vec_error = fmax(row->vec_error, vector_error(col, q, j));
        }
    }
    free(col);

    printf("  convergiu            : %s\n", d->converged ? "sim" : "NAO");
    printf("  %-21s: %d\n", m->run == eigen_jacobi ? "varreduras" : "iteracoes", d->iterations);
    printf("  tempo                : %.3f ms\n", ms);
    char buf[48];
    printf("  max ||Av - lambda v||: %s\n", decimal(row->residual, buf, sizeof buf));
    char label[32];
    snprintf(label, sizeof label, "max |lambda - %s|", ref);
    printf("  %-21s: %s\n", label, decimal(row->error, buf, sizeof buf));
    snprintf(label, sizeof label, "max ||v - v_%s||", ref);
    printf("  %-21s: %s\n", label, decimal(row->vec_error, buf, sizeof buf));
    print_values("autovalores", d->values, n);
    printf("  V (autovetores nas colunas):\n");
    print_matrix_indented(d->vectors);
    print_diagonalized(a, d->vectors);
    print_pairs(d->values, d->vectors);
}

static void report_pair(const Matrix *a, const char *name, const EigenPair *p,
                        const double *exact, const Matrix *q, size_t j, const char *ref,
                        double ms, Row *row)
{
    *row = (Row){.name = name, .ms = ms};

    printf("\n  >> %s\n", name);
    if (!p->vector)
    {
        printf("  ERRO: o metodo nao pode ser aplicado (matriz singular para o deslocamento?)\n");
        return;
    }

    row->ok = true;
    row->converged = p->converged;
    row->iterations = p->iterations;
    row->residual = p->residual;
    row->error = fabs(p->value - exact[j]);
    row->vec_error = vector_error(p->vector, q, j);

    printf("  convergiu            : %s\n", p->converged ? "sim" : "NAO");
    printf("  iteracoes            : %d\n", p->iterations);
    printf("  tempo                : %.3f ms\n", ms);
    char label[32], buf[48];
    printf("  lambda               : %s\n", decimal(p->value, buf, sizeof buf));
    snprintf(label, sizeof label, "lambda (%s)", ref);
    printf("  %-21s: %s\n", label, decimal(exact[j], buf, sizeof buf));
    snprintf(label, sizeof label, "|lambda - %s|", ref);
    printf("  %-21s: %s\n", label, decimal(row->error, buf, sizeof buf));
    snprintf(label, sizeof label, "||v - v_%s||", ref);
    printf("  %-21s: %s\n", label, decimal(row->vec_error, buf, sizeof buf));
    printf("  ||Av - lambda v||    : %s\n", decimal(p->residual, buf, sizeof buf));
    print_values("autovetor v", p->vector, p->n);

    // A·v e λ·v lado a lado: devem coincidir.
    double *av = malloc(p->n * sizeof *av);
    double *lv = malloc(p->n * sizeof *lv);
    if (av && lv)
    {
        matrix_mul_vec(a, p->vector, av);
        for (size_t i = 0; i < p->n; ++i)
            lv[i] = p->value * p->vector[i];
        print_values("A v", av, p->n);
        print_values("lambda v", lv, p->n);
    }
    free(av);
    free(lv);
}

// Gera A e os autopares de comparação (exact, q). FROM_EIGEN: autopares sorteados e
// A = Q·Λ·Qᵀ (exatos). DIRECT: elementos de A sorteados e autopares do Householder
// (referência numérica). Retorna NULL em caso de erro.
static Matrix *generate_case(size_t n, Generation gen, double *exact, Matrix **q)
{
    if (gen == GEN_FROM_EIGEN)
    {
        Matrix *a = matrix_random_symmetric_from_eigen(n, VALUE_MIN, VALUE_MAX, exact, q);
        if (!a)
            return NULL;

        printf("  Autovalores sorteados (exatos, crescente):\n");
        print_values("lambda", exact, n);
        printf("  Q (autovetores sorteados nas colunas):\n");
        print_matrix_indented(*q);
        printf("  A = Q * diag(lambda) * Q^T:\n");
        print_matrix_indented(a);
        printf("  simetrica? %s\n", matrix_is_symmetric(a, 0.0) ? "sim" : "nao");
        return a;
    }

    Matrix *a = matrix_random_symmetric(n, VALUE_MIN, VALUE_MAX);
    if (!a)
        return NULL;

    printf("  A (elementos sorteados):\n");
    print_matrix_indented(a);
    printf("  simetrica? %s\n", matrix_is_symmetric(a, 0.0) ? "sim" : "nao");

    EigenDecomposition ref = eigen_householder_qr(a, TOL, MAX_ITER);
    if (!ref.values)
    {
        printf("  ERRO: o metodo de referencia (Householder) falhou\n");
        matrix_destroy(a);
        return NULL;
    }
    for (size_t i = 0; i < n; ++i)
        exact[i] = ref.values[i];
    *q = ref.vectors; // a referência fica com os autovetores
    free(ref.values);

    printf("\n  Espectro de referencia (Householder, crescente):\n");
    print_values("lambda", exact, n);
    return a;
}

// Matriz NÃO simétrica dos métodos completos, com os mesmos autovalores da simétrica:
// G = X·Λ·X⁻¹, com X aleatória (colunas unitárias, sinal fixo). Os autopares de G são
// exatos: (values[k], coluna k de X). Retorna NULL em caso de erro.
static Matrix *generate_general(const double *values, size_t n, Matrix **x)
{
    *x = matrix_create(n, n);
    if (!*x)
        return NULL;
    matrix_fill_random(*x, -1.0, 1.0);
    normalize_columns(*x);
    fix_column_signs(*x);

    Matrix *g = matrix_from_eigen(*x, values);
    if (!g)
    {
        matrix_destroy(*x);
        *x = NULL;
        return NULL;
    }

    printf("\n  Matriz dos metodos completos (NAO simetrica, mesmos autovalores):\n");
    printf("  X (autovetores sorteados nas colunas, nao ortogonais):\n");
    print_matrix_indented(*x);
    printf("  G = X * diag(lambda) * X^-1:\n");
    print_matrix_indented(g);
    printf("  simetrica? %s\n", matrix_is_symmetric(g, 1e-12) ? "sim" : "nao");
    return g;
}

// Roda os cinco métodos e compara com os autopares de referência. Os métodos completos
// usam a não simétrica g (autovetores nas colunas de x, sempre exatos); a potência e a
// potência inversa usam a simétrica a (autovetores nas colunas de q, conforme ref).
// Os autovalores (exact) são os mesmos nas duas. Preenche as linhas de summary.
static void run_methods(const Matrix *a, const Matrix *g, const double *exact,
                        const Matrix *q, const Matrix *x, const char *ref,
                        CaseSummary *summary)
{
    const size_t n = a->rows;

    // Maior e menor |λ|, esperados na potência e na potência inversa.
    size_t imax = 0, imin = 0;
    for (size_t i = 1; i < n; ++i)
    {
        if (fabs(exact[i]) > fabs(exact[imax]))
            imax = i;
        if (fabs(exact[i]) < fabs(exact[imin]))
            imin = i;
    }

    // Razões que governam a convergência da potência (|λ₂/λ₁|) e da inversa (|λₙ/λₙ₋₁|).
    if (n > 1)
    {
        double second_max = 0.0, second_min = INFINITY;
        for (size_t i = 0; i < n; ++i)
        {
            if (i != imax)
                second_max = fmax(second_max, fabs(exact[i]));
            if (i != imin)
                second_min = fmin(second_min, fabs(exact[i]));
        }
        printf("  razao de convergencia potencia |l2/l1|          = %.4f\n",
               second_max / fabs(exact[imax]));
        printf("  razao de convergencia inversa  |l_n/l_(n-1)|    = %.4f\n",
               fabs(exact[imin]) / second_min);
    }

    // Métodos completos, na não simétrica g.
    for (size_t k = 0; k < N_FULL; ++k)
    {
        const clock_t start = clock();
        EigenDecomposition d = FULL_METHODS[k].run(g, TOL, FULL_METHODS[k].max_iter);
        const double ms = elapsed_ms(start);

        report_full(g, &FULL_METHODS[k], &d, exact, x, "exato", ms, &summary->rows[k]);
        eigen_decomposition_destroy(&d);
    }

    // Potência e potência inversa, na simétrica a.
    clock_t start = clock();
    EigenPair pw = eigen_power(a, NULL, TOL, MAX_ITER);
    double pw_ms = elapsed_ms(start);

    start = clock();
    EigenPair inv = eigen_inverse_power(a, 0.0, NULL, TOL, MAX_ITER);
    double inv_ms = elapsed_ms(start);

    report_pair(a, "Potencia (maior |lambda|)", &pw, exact, q, imax, ref, pw_ms,
                &summary->rows[N_FULL]);
    report_pair(a, "Potencia inversa, sigma = 0 (menor |lambda|)", &inv, exact, q, imin, ref,
                inv_ms,
                &summary->rows[N_FULL + 1]);
    printf("\n");

    eigen_pair_destroy(&pw);
    eigen_pair_destroy(&inv);
}

bool run_case(size_t n, Generation gen, CaseSummary *summary)
{
    snprintf(summary->label, sizeof summary->label, "%zux%zu", n, n);

    rule('=');
    printf("CASO %zux%zu\n", n, n);
    rule('=');

    // Autopares de comparação: exatos (FROM_EIGEN) ou do Householder (DIRECT).
    const char *ref = (gen == GEN_FROM_EIGEN) ? "exato" : "ref";
    double *exact = malloc(n * sizeof *exact);
    Matrix *q = NULL, *x = NULL;
    printf("  Matriz da potencia e da potencia inversa (simetrica):\n");
    Matrix *a = exact ? generate_case(n, gen, exact, &q) : NULL;
    Matrix *g = a ? generate_general(exact, n, &x) : NULL;
    if (!g)
    {
        matrix_destroy(a);
        matrix_destroy(q);
        free(exact);
        return false;
    }

    run_methods(a, g, exact, q, x, ref, summary);

    matrix_destroy(a);
    matrix_destroy(q);
    matrix_destroy(g);
    matrix_destroy(x);
    free(exact);
    return true;
}

// --- casos especiais ---

typedef struct
{
    const char *title;
    const char *label;  // no resumo
    const char *note;   // o que se espera
    double values[SPECIAL_N]; // autovalores, em ordem crescente
} SpecialCase;

static const SpecialCase SPECIAL_CASES[N_SPECIAL] = {
    {"AUTOVALOR ZERO (A SINGULAR)", "zero",
     "  A tem autovalor 0, entao e singular. A potencia inversa com sigma = 0 precisa\n"
     "  fatorar A - 0*I = A, e a LU encontra um pivo nulo: ERRO. A potencia e a Iteracao\n"
     "  QR nao dependem de a matriz ser inversivel e encontram lambda = 0 normalmente.",
     {-5.0, 0.0, 2.0, 7.0}},
    {"AUTOVALOR REPETIDO", "repetido",
     "  lambda = 2 aparece duas vezes: seus autovetores formam um plano (autoespaco de\n"
     "  dimensao 2) e qualquer base ortonormal dele serve. Os metodos acham lambda e um v\n"
     "  correto (residuo pequeno), mas v nao precisa ser a coluna de Q: erro v grande.\n"
     "  A razao da inversa (1.0) engana: dentro do plano nao ha o que separar; quem\n"
     "  manda e o proximo autovalor distinto, |2 / -3| = 0.667.",
     {-3.0, 2.0, 2.0, 6.0}},
    {"MODULOS IGUAIS COM SINAIS OPOSTOS", "+-",
     "  |-6| = |6| e |-1| = |1|. A potencia, a inversa (sigma = 0) e a Iteracao QR sem\n"
     "  deslocamento separam os autovalores pelo modulo, entao nao separam esses pares e\n"
     "  param no limite de iteracoes sem convergir. Jacobi (rotacoes) e Householder\n"
     "  (deslocamento de Wilkinson) nao dependem do modulo e convergem.",
     {-6.0, -1.0, 1.0, 6.0}},
    {"TODOS OS AUTOVALORES IGUAIS", "iguais",
     "  A = G = 4I (a menos de arredondamento): ja sao diagonais e todo vetor e autovetor.\n"
     "  Os metodos param na hora (0 ou 1 iteracao) com lambda exato e residuo ~1e-15, mas\n"
     "  devolvem outra base, diferente de Q e X: erro v grande sem que o resultado esteja\n"
     "  errado.",
     {4.0, 4.0, 4.0, 4.0}},
};

bool run_special_case(size_t index, CaseSummary *summary)
{
    const SpecialCase *c = &SPECIAL_CASES[index];
    const size_t n = SPECIAL_N;
    snprintf(summary->label, sizeof summary->label, "%zux%zu %s", n, n, c->label);

    rule('=');
    printf("CASO ESPECIAL %zu: %s (%zux%zu)\n", index + 1, c->title, n, n);
    rule('=');
    printf("%s\n\n", c->note);

    // Mesma geração do caso padrão, mas com os autovalores escolhidos.
    Matrix *q = matrix_random_orthogonal(n);
    if (!q)
        return false;
    fix_column_signs(q);
    Matrix *a = matrix_symmetric_from_eigen(q, c->values);
    if (!a)
    {
        matrix_destroy(q);
        return false;
    }

    printf("  Matriz da potencia e da potencia inversa (simetrica):\n");
    printf("  Autovalores escolhidos (exatos, crescente):\n");
    print_values("lambda", c->values, n);
    printf("  Q (autovetores sorteados nas colunas):\n");
    print_matrix_indented(q);
    printf("  A = Q * diag(lambda) * Q^T:\n");
    print_matrix_indented(a);

    Matrix *x = NULL;
    Matrix *g = generate_general(c->values, n, &x);
    if (!g)
    {
        matrix_destroy(a);
        matrix_destroy(q);
        return false;
    }

    run_methods(a, g, c->values, q, x, "exato", summary);

    matrix_destroy(a);
    matrix_destroy(q);
    matrix_destroy(g);
    matrix_destroy(x);
    return true;
}

void print_summary(const CaseSummary *cases, size_t count)
{
    rule('=');
    printf("RESUMO\n");
    rule('=');
    printf("%-14s %-46s %-5s %8s %10s   %-36s %-36s %s\n", "caso", "metodo", "conv", "iter",
           "tempo(ms)", "erro lambda", "erro v", "residuo");
    rule('-');

    for (size_t c = 0; c < count; ++c)
    {
        const char *size = cases[c].label;

        for (size_t k = 0; k < N_METHODS; ++k)
        {
            const Row *r = &cases[c].rows[k];
            if (!r->ok)
            {
                printf("%-14s %-46s %s\n", k == 0 ? size : "", r->name, "ERRO");
                continue;
            }

            char e1[48], e2[48], e3[48];
            printf("%-14s %-46s %-5s %8d %10.3f   %-36s %-36s %s\n", k == 0 ? size : "",
                   r->name, r->converged ? "sim" : "NAO", r->iterations, r->ms,
                   decimal(r->error, e1, sizeof e1), decimal(r->vec_error, e2, sizeof e2),
                   decimal(r->residual, e3, sizeof e3));
        }
        if (c + 1 < count)
            rule('-');
    }
}

size_t parse_args(int argc, char **argv, size_t *sizes, Generation *gen)
{
    size_t count = 0;
    *gen = GEN_FROM_EIGEN;

    for (int i = 1; i < argc; ++i)
    {
        if (strcmp(argv[i], "--direta") == 0 || strcmp(argv[i], "-d") == 0)
        {
            *gen = GEN_DIRECT;
            continue;
        }

        char *end;
        const long n = strtol(argv[i], &end, 10);
        if (*end != '\0' || n < 1)
        {
            fprintf(stderr, "argumento invalido: %s\n", argv[i]);
            return 0;
        }
        if (count < MAX_SIZES)
            sizes[count++] = (size_t)n;
    }

    if (count == 0)
        for (size_t i = 0; i < sizeof DEFAULT_SIZES / sizeof DEFAULT_SIZES[0]; ++i)
            sizes[count++] = DEFAULT_SIZES[i];

    return count;
}

void print_report_header(Generation gen)
{
    printf("RELATORIO — AUTOVALORES E AUTOVETORES DE MATRIZES ALEATORIAS\n");
    printf("Potencia e potencia inversa: matriz SIMETRICA A.\n");
    printf("Iteracao QR, Jacobi e Householder: matriz NAO simetrica G = X * diag(lambda) * X^-1,\n");
    printf("com X aleatoria e os mesmos autovalores de A. Erros dos metodos completos sempre em\n");
    printf("relacao aos autopares exatos de G.\n\n");
    if (gen == GEN_FROM_EIGEN)
    {
        printf("A = Q * diag(lambda) * Q^T: Q ortogonal aleatoria (autovetores),\n");
        printf("autovalores uniformes em [%.1f, %.1f], semente %u\n", VALUE_MIN, VALUE_MAX,
               SEED);
    }
    else
        printf("Elementos uniformes em [%.1f, %.1f], semente %u\n", VALUE_MIN, VALUE_MAX, SEED);
    char buf[48];
    printf("Tolerancia %s; ate %d iteracoes (%d varreduras no Jacobi)\n",
           decimal(TOL, buf, sizeof buf), MAX_ITER, MAX_SWEEPS);
    printf("Criterios: potencia/inversa  ||Av - lambda v|| <= tol * max(1, |lambda|)\n");
    printf("           QR/Jacobi                 abaixo da diagonal <= tol * ||A||_F\n");
    printf("           Householder+QR            deflacao de cada subdiagonal desprezivel\n");
    if (gen == GEN_FROM_EIGEN)
        printf("Erros medidos em relacao aos autopares exatos (os sorteados)\n");
    else
        printf("Erros medidos em relacao ao Householder (referencia)\n");
    printf("Casos especiais (%dx%d): autovalores escolhidos (zero, repetidos, mesmo modulo),\n",
           SPECIAL_N, SPECIAL_N);
    printf("A = Q * diag(lambda) * Q^T, G = X * diag(lambda) * X^-1 e erros em relacao aos\n");
    printf("autopares exatos\n\n");
}
