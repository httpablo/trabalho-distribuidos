#include <stdio.h>
#include <stdlib.h>
#include <omp.h>
#include "sha256.h"
#include "regras.h"
#include "leitura.h"

// Imprime um alvo (8 inteiros) de volta em hexadecimal
void imprimirHash(const uint32_t *h)
{
    for (int i = 0; i < 8; i++)
    {
        printf("%02x", (h[i] >> 24) & 0xff);
        printf("%02x", (h[i] >> 16) & 0xff);
        printf("%02x", (h[i] >> 8) & 0xff);
        printf("%02x", h[i] & 0xff);
    }
}

int main(int argc, char *argv[])
{
    // arquivo de palavras, arquivo de alvos, número de threads
    const char *arqLista = (argc > 1) ? argv[1] : "rockyou.txt";
    const char *arqAlvos = (argc > 2) ? argv[2] : "alvos.txt";
    int nThreads = (argc > 3) ? atoi(argv[3]) : omp_get_max_threads();

    // Carrega os alvos e a lista de palavras
    ListaAlvos alvos = carregarAlvos(arqAlvos);
    ListaPalavras palavras = carregarPalavras(arqLista);

    // Configura o número de threads do OpenMP
    omp_set_num_threads(nThreads);

    printf("%d palavras, %d regras, %d alvos, %d threads\n",
           palavras.total, NUM_REGRAS, alvos.total, nThreads);

    // Vetores para armazenar os resultados
    char *encontradas = (char *)calloc((size_t)alvos.total * 64, 1);
    int *achou = (int *)calloc(alvos.total, sizeof(int));

    long long totalCandidatas = (long long)palavras.total * NUM_REGRAS;

    double t0 = omp_get_wtime();

// Cada thread fica com uma faixa das candidatas
#pragma omp parallel for
    for (long long idx = 0; idx < totalCandidatas; idx++)
    {
        long long p = idx / NUM_REGRAS;
        int regra = idx % NUM_REGRAS;

        // Thread monta a palavra candidata aplicando a regra correspondente e calcula o hash
        const char *palavra = palavras.buffer + palavras.offsets[p];
        int tam = (int)(palavras.offsets[p + 1] - palavras.offsets[p]);

        char candidata[64];
        int lc = aplicarRegra(palavra, tam, regra, candidata);

        unsigned char hash[32];
        sha256((const unsigned char *)candidata, lc, hash);

        // Converte o hash de 32 bytes em 8 inteiros de 32 bits
        uint32_t h0 = ((uint32_t)hash[0] << 24) | ((uint32_t)hash[1] << 16) | ((uint32_t)hash[2] << 8) | hash[3];
        uint32_t h1 = ((uint32_t)hash[4] << 24) | ((uint32_t)hash[5] << 16) | ((uint32_t)hash[6] << 8) | hash[7];
        uint32_t h2 = ((uint32_t)hash[8] << 24) | ((uint32_t)hash[9] << 16) | ((uint32_t)hash[10] << 8) | hash[11];
        uint32_t h3 = ((uint32_t)hash[12] << 24) | ((uint32_t)hash[13] << 16) | ((uint32_t)hash[14] << 8) | hash[15];
        uint32_t h4 = ((uint32_t)hash[16] << 24) | ((uint32_t)hash[17] << 16) | ((uint32_t)hash[18] << 8) | hash[19];
        uint32_t h5 = ((uint32_t)hash[20] << 24) | ((uint32_t)hash[21] << 16) | ((uint32_t)hash[22] << 8) | hash[23];
        uint32_t h6 = ((uint32_t)hash[24] << 24) | ((uint32_t)hash[25] << 16) | ((uint32_t)hash[26] << 8) | hash[27];
        uint32_t h7 = ((uint32_t)hash[28] << 24) | ((uint32_t)hash[29] << 16) | ((uint32_t)hash[30] << 8) | hash[31];

        // Compara o hash com todos os alvos
        for (int a = 0; a < alvos.total; a++)
        {
            if (h0 == alvos.hash[a * 8] && h1 == alvos.hash[a * 8 + 1] &&
                h2 == alvos.hash[a * 8 + 2] && h3 == alvos.hash[a * 8 + 3] &&
                h4 == alvos.hash[a * 8 + 4] && h5 == alvos.hash[a * 8 + 5] &&
                h6 == alvos.hash[a * 8 + 6] && h7 == alvos.hash[a * 8 + 7])
            {
                // Se ainda não encontrou, marca como encontrada e copia a candidata
#pragma omp critical
                {
                    // Se ainda não encontrou, marca como encontrada e copia a candidata
                    if (!achou[a])
                    {   
                        achou[a] = 1;
                        for (int k = 0; k < lc; k++)
                            encontradas[a * 64 + k] = candidata[k];
                        encontradas[a * 64 + lc] = '\0';
                    }
                }
            }
        }
    }

    // Calcula o tempo total de execução
    double tempo = omp_get_wtime() - t0;

    // Imprime os resultados
    for (int a = 0; a < alvos.total; a++)
    {
        imprimirHash(&alvos.hash[a * 8]);
        if (achou[a])
            printf(" -> %s\n", &encontradas[a * 64]);
        else
            printf(" -> (não encontrada)\n");
    }

    printf("Candidatas testadas: %lld\n", totalCandidatas);
    printf("Tempo de busca: %.3f s\n", tempo);

    free(encontradas);
    free(achou);
    free(palavras.buffer);
    free(palavras.offsets);
    free(alvos.hash);
    return 0;
}
