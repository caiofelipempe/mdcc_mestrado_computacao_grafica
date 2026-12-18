// main.c — relatório dos métodos de autovalores/autovetores em matrizes aleatórias.
//
// A potência e a potência inversa rodam numa matriz simétrica A. A Iteração QR, o Jacobi
// e o Householder+QR rodam numa matriz NÃO simétrica G = X·Λ·X⁻¹ com os mesmos
// autovalores (Jacobi e Householder exigem simetria e dão ERRO).
//
// Uso:
//   algebra_linear                 → tamanhos padrão (3, 5 e 10)
//   algebra_linear 4 8 20          → tamanhos escolhidos na linha de comando
//   algebra_linear --direta [n...] → elementos sorteados diretamente (sem autopares
//                                    conhecidos; a referência é o Householder)
//
// Sem --direta, A é gerada a partir de autovetores e autovalores sorteados (A = Q·Λ·Qᵀ) e
// os erros são medidos em relação a esses valores exatos. G é sempre gerada a partir dos
// autovalores de A, então os erros dos métodos completos são sempre exatos.
//
// Depois dos casos aleatórios, o relatório sempre inclui os casos especiais 4×4, com
// autovalores escolhidos para provocar exceções: zero, repetidos, módulos iguais.
//
// O relatório é gravado em REPORT_FILE (relatório.txt, na pasta onde o programa roda).
//
// Os demais parâmetros (semente, tolerância, limites de iteração, intervalo dos valores
// sorteados) ficam em linear_algebra.h.
#include "linear_algebra.h"

#include <stdio.h>
#include <stdlib.h>

int main(int argc, char **argv)
{
    size_t sizes[MAX_SIZES];
    Generation gen;
    const size_t count = parse_args(argc, argv, sizes, &gen);
    if (count == 0)
        return 1;

    // Redireciona a saída padrão: todos os printf do relatório vão para o arquivo.
    if (!freopen(REPORT_FILE, "w", stdout))
    {
        fprintf(stderr, "nao foi possivel criar %s\n", REPORT_FILE);
        return 1;
    }

    srand(SEED);
    print_report_header(gen);

    CaseSummary cases[MAX_SIZES + N_SPECIAL];
    size_t done = 0;
    for (size_t i = 0; i < count; ++i)
        if (run_case(sizes[i], gen, &cases[done]))
            ++done;

    // Casos especiais: autovalores zero, repetidos ou de mesmo módulo.
    for (size_t i = 0; i < N_SPECIAL; ++i)
        if (run_special_case(i, &cases[done]))
            ++done;

    print_summary(cases, done);
    fclose(stdout);

    fprintf(stderr, "relatorio gravado em %s\n", REPORT_FILE);
    return done == count + N_SPECIAL ? 0 : 1;
}
