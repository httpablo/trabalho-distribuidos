#include <stdio.h>
#include <stdlib.h>
#include <time.h>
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
    const char *arqLista = (argc > 1) ? argv[1] : "rockyou.txt";
    const char *arqAlvos = (argc > 2) ? argv[2] : "alvos.txt";

    ListaAlvos alvos = carregarAlvos(arqAlvos);
    ListaPalavras palavras = carregarPalavras(arqLista);

    printf("%d palavras, %d regras, %d alvos\n",
           palavras.total, NUM_REGRAS, alvos.total);

    // Guarda a senha encontrada de cada alvo
    char *encontradas = (char *)calloc((size_t)alvos.total * 64, 1);
    int *achou = (int *)calloc(alvos.total, sizeof(int));

    long long totalCandidatas = (long long)palavras.total * NUM_REGRAS;

    struct timespec t0, t1;
    clock_gettime(CLOCK_MONOTONIC, &t0);

    for (long long idx = 0; idx < totalCandidatas; idx++)
    {
        long long p = idx / NUM_REGRAS;
        int regra = idx % NUM_REGRAS;

        const char *palavra = palavras.buffer + palavras.offsets[p];
        int tam = (int)(palavras.offsets[p + 1] - palavras.offsets[p]);

        char candidata[64];
        int lc = aplicarRegra(palavra, tam, regra, candidata);

        unsigned char hash[32];
        sha256((const unsigned char *)candidata, lc, hash);

        uint32_t h0 = ((uint32_t)hash[0] << 24) | ((uint32_t)hash[1] << 16) | ((uint32_t)hash[2] << 8) | hash[3];
        uint32_t h1 = ((uint32_t)hash[4] << 24) | ((uint32_t)hash[5] << 16) | ((uint32_t)hash[6] << 8) | hash[7];
        uint32_t h2 = ((uint32_t)hash[8] << 24) | ((uint32_t)hash[9] << 16) | ((uint32_t)hash[10] << 8) | hash[11];
        uint32_t h3 = ((uint32_t)hash[12] << 24) | ((uint32_t)hash[13] << 16) | ((uint32_t)hash[14] << 8) | hash[15];
        uint32_t h4 = ((uint32_t)hash[16] << 24) | ((uint32_t)hash[17] << 16) | ((uint32_t)hash[18] << 8) | hash[19];
        uint32_t h5 = ((uint32_t)hash[20] << 24) | ((uint32_t)hash[21] << 16) | ((uint32_t)hash[22] << 8) | hash[23];
        uint32_t h6 = ((uint32_t)hash[24] << 24) | ((uint32_t)hash[25] << 16) | ((uint32_t)hash[26] << 8) | hash[27];
        uint32_t h7 = ((uint32_t)hash[28] << 24) | ((uint32_t)hash[29] << 16) | ((uint32_t)hash[30] << 8) | hash[31];

        for (int a = 0; a < alvos.total; a++)
        {
            if (!achou[a] &&
                h0 == alvos.hash[a * 8] && h1 == alvos.hash[a * 8 + 1] &&
                h2 == alvos.hash[a * 8 + 2] && h3 == alvos.hash[a * 8 + 3] &&
                h4 == alvos.hash[a * 8 + 4] && h5 == alvos.hash[a * 8 + 5] &&
                h6 == alvos.hash[a * 8 + 6] && h7 == alvos.hash[a * 8 + 7])
            {
                achou[a] = 1;
                for (int k = 0; k < lc; k++)
                    encontradas[a * 64 + k] = candidata[k];
                encontradas[a * 64 + lc] = '\0';
            }
        }
    }

    clock_gettime(CLOCK_MONOTONIC, &t1);
    double tempo = (t1.tv_sec - t0.tv_sec) + (t1.tv_nsec - t0.tv_nsec) / 1e9;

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
