#include <stdio.h>
#include <stdlib.h>
#include <cuda_runtime.h>
#include "sha256.h"
#include "regras.h"
#include "leitura.h"

// Uma thread por par palavra x regra
__global__ void tentarSenhas(const char *buffer, const long long *offsets,
                             long long totalCandidatas,
                             const uint32_t *alvos, int nAlvos,
                             int *achou, char *encontradas)
{
    // Cada thread processa uma candidata
    long long idx = (long long)blockDim.x * blockIdx.x + threadIdx.x;
    if (idx >= totalCandidatas)
        return;

    // Thread monta a palavra candidata aplicando a regra correspondente e calcula o hash
    long long p = idx / NUM_REGRAS;
    int regra = idx % NUM_REGRAS;

    const char *palavra = buffer + offsets[p];
    int tam = (int)(offsets[p + 1] - offsets[p]);

    // Aplica a regra e calcula o hash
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

    for (int a = 0; a < nAlvos; a++)
    {
        if (h0 == alvos[a * 8] && h1 == alvos[a * 8 + 1] &&
            h2 == alvos[a * 8 + 2] && h3 == alvos[a * 8 + 3] &&
            h4 == alvos[a * 8 + 4] && h5 == alvos[a * 8 + 5] &&
            h6 == alvos[a * 8 + 6] && h7 == alvos[a * 8 + 7])
        {
            // Só a primeira thread que achar grava a senha
            if (atomicExch(&achou[a], 1) == 0)
            {
                for (int k = 0; k < lc; k++)
                    encontradas[a * 64 + k] = candidata[k];
                encontradas[a * 64 + lc] = '\0';
            }
        }
    }
}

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

    long long totalCandidatas = (long long)palavras.total * NUM_REGRAS;
    long long tamBuffer = palavras.offsets[palavras.total];

    printf("%d palavras, %d regras, %d alvos\n",
           palavras.total, NUM_REGRAS, alvos.total);

    // Aloca memória na GPU
    char *d_buffer;
    long long *d_offsets;
    uint32_t *d_alvos;
    int *d_achou;
    char *d_encontradas;
    cudaMalloc((void **)&d_buffer, tamBuffer);
    cudaMalloc((void **)&d_offsets, (palavras.total + 1) * sizeof(long long));
    cudaMalloc((void **)&d_alvos, alvos.total * 8 * sizeof(uint32_t));
    cudaMalloc((void **)&d_achou, alvos.total * sizeof(int));
    cudaMalloc((void **)&d_encontradas, alvos.total * 64);

    int *achou = (int *)malloc(alvos.total * sizeof(int));
    char *encontradas = (char *)malloc(alvos.total * 64);

    int threadsPorBloco = 256;
    long long blocos = (totalCandidatas + threadsPorBloco - 1) / threadsPorBloco;

    // Cria eventos para medir o tempo
    cudaEvent_t iniTotal, fimTotal, ini, fim;
    cudaEventCreate(&iniTotal);
    cudaEventCreate(&fimTotal);
    cudaEventCreate(&ini);
    cudaEventCreate(&fim);

    // O tempo total na GPU inclui as cópias host<->device
    cudaEventRecord(iniTotal);
    
    // Copia os dados para a GPU
    cudaMemcpy(d_buffer, palavras.buffer, tamBuffer, cudaMemcpyHostToDevice);
    cudaMemcpy(d_offsets, palavras.offsets, (palavras.total + 1) * sizeof(long long), cudaMemcpyHostToDevice);
    cudaMemcpy(d_alvos, alvos.hash, alvos.total * 8 * sizeof(uint32_t), cudaMemcpyHostToDevice);
    cudaMemset(d_achou, 0, alvos.total * sizeof(int));
    cudaMemset(d_encontradas, 0, alvos.total * 64);

    // Cronometra só a busca (o kernel)
    cudaEventRecord(ini);
    
    // Lança o kernel e dispara as threads
    tentarSenhas<<<(unsigned int)blocos, threadsPorBloco>>>(
        d_buffer, d_offsets, totalCandidatas, d_alvos, alvos.total, d_achou, d_encontradas);

    cudaError_t err = cudaGetLastError();
    if (err != cudaSuccess)
        printf("Erro no kernel: %s\n", cudaGetErrorString(err));

    cudaEventRecord(fim);

    // Traz os resultados de volta para o host
    cudaMemcpy(achou, d_achou, alvos.total * sizeof(int), cudaMemcpyDeviceToHost);
    cudaMemcpy(encontradas, d_encontradas, alvos.total * 64, cudaMemcpyDeviceToHost);

    cudaEventRecord(fimTotal);
    cudaDeviceSynchronize();

    // Calcula os tempos
    float ms = 0, msTotal = 0;
    cudaEventElapsedTime(&ms, ini, fim);
    cudaEventElapsedTime(&msTotal, iniTotal, fimTotal);
    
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
    printf("Tempo de busca: %.3f s\n", ms / 1000.0);
    printf("Tempo total na GPU (com cópia): %.3f s\n", msTotal / 1000.0);

    free(achou);
    free(encontradas);
    free(palavras.buffer);
    free(palavras.offsets);
    free(alvos.hash);
    cudaFree(d_buffer);
    cudaFree(d_offsets);
    cudaFree(d_alvos);
    cudaFree(d_achou);
    cudaFree(d_encontradas);
    return 0;
}
