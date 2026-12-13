// main.c — relatório dos métodos de autovalores/autovetores em matrizes simétricas aleatórias.
//
// Uso:
//   algebra_linear        → tamanhos padrão (3, 5 e 10)
//   algebra_linear 4 8 20 → tamanhos escolhidos na linha de comando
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
    const size_t count = parse_sizes(argc, argv, sizes);
    if (count == 0)
        return 1;

    // Redireciona a saída padrão: todos os printf do relatório vão para o arquivo.
    if (!freopen(REPORT_FILE, "w", stdout))
    {
        fprintf(stderr, "nao foi possivel criar %s\n", REPORT_FILE);
        return 1;
    }

    srand(SEED);
    print_report_header();

    CaseSummary cases[MAX_SIZES];
    size_t done = 0;
    for (size_t i = 0; i < count; ++i)
        if (run_case(sizes[i], &cases[done]))
            ++done;

    print_summary(cases, done);
    fclose(stdout);

    fprintf(stderr, "relatorio gravado em %s\n", REPORT_FILE);
    return done == count ? 0 : 1;
}
