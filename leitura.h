#ifndef LEITURA_H
#define LEITURA_H

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

// Tamanho máximo de palavra (o bloco único do SHA-256 vai até 55 bytes)
#define MAX_PALAVRA 48

// Palavras concatenadas em "buffer"; offsets[p]..offsets[p+1] delimita a palavra p
typedef struct
{
    char *buffer;
    long long *offsets;
    int total;
} ListaPalavras;

// Alvos: 8 inteiros de 32 bits por hash
typedef struct
{
    uint32_t *hash;
    int total;
} ListaAlvos;

// Carrega o rockyou; tira \r e \n e descarta vazias ou maiores que MAX_PALAVRA
static ListaPalavras carregarPalavras(const char *arquivo)
{
    FILE *f = fopen(arquivo, "r");
    if (f == NULL)
    {
        printf("Erro ao abrir %s\n", arquivo);
        exit(1);
    }

    long long capBuffer = 1024 * 1024; // 1 MB inicial
    int capOffsets = 65536;
    ListaPalavras lista;
    lista.buffer = (char *)malloc(capBuffer);
    lista.offsets = (long long *)malloc(capOffsets * sizeof(long long));
    lista.total = 0;

    long long pos = 0;
    lista.offsets[0] = 0;

    char linha[256];
    while (fgets(linha, sizeof(linha), f) != NULL)
    {
        // Tira o \r e \n do fim
        int tam = 0;
        while (linha[tam] != '\0' && linha[tam] != '\n' && linha[tam] != '\r')
            tam++;

        // Se a linha não coube no buffer, descarta o resto dela
        if (tam == (int)sizeof(linha) - 1 && linha[tam] == '\0')
        {
            int c;
            while ((c = fgetc(f)) != '\n' && c != EOF)
                ;
            continue;
        }

        if (tam == 0 || tam > MAX_PALAVRA)
            continue;

        // Cresce o buffer de palavras se precisar
        if (pos + tam >= capBuffer)
        {
            capBuffer *= 2;
            lista.buffer = (char *)realloc(lista.buffer, capBuffer);
        }
        // Cresce o vetor de offsets se precisar
        if (lista.total + 1 >= capOffsets)
        {
            capOffsets *= 2;
            lista.offsets = (long long *)realloc(lista.offsets, capOffsets * sizeof(long long));
        }

        for (int i = 0; i < tam; i++)
            lista.buffer[pos + i] = linha[i];
        pos += tam;
        lista.total++;
        lista.offsets[lista.total] = pos;
    }

    fclose(f);
    return lista;
}

// Converte um caractere hexadecimal no seu valor numérico
static int valorHex(char c)
{
    if (c >= '0' && c <= '9')
        return c - '0';
    if (c >= 'a' && c <= 'f')
        return c - 'a' + 10;
    if (c >= 'A' && c <= 'F')
        return c - 'A' + 10;
    return 0;
}

// Carrega os alvos (um SHA-256 em hexadecimal por linha) para binário
static ListaAlvos carregarAlvos(const char *arquivo)
{
    FILE *f = fopen(arquivo, "r");
    if (f == NULL)
    {
        printf("Erro ao abrir %s\n", arquivo);
        exit(1);
    }

    int cap = 1024;
    ListaAlvos lista;
    lista.hash = (uint32_t *)malloc(cap * 8 * sizeof(uint32_t));
    lista.total = 0;

    char linha[128];
    while (fgets(linha, sizeof(linha), f) != NULL)
    {
        // Só aceita linhas com 64 caracteres hexadecimais
        int tam = 0;
        while (linha[tam] != '\0' && linha[tam] != '\n' && linha[tam] != '\r')
            tam++;
        if (tam != 64)
            continue;

        if (lista.total + 1 >= cap)
        {
            cap *= 2;
            lista.hash = (uint32_t *)realloc(lista.hash, cap * 8 * sizeof(uint32_t));
        }

        // 64 hex -> 32 bytes -> 8 inteiros de 32 bits
        unsigned char b[32];
        for (int i = 0; i < 32; i++)
            b[i] = valorHex(linha[i * 2]) * 16 + valorHex(linha[i * 2 + 1]);

        for (int i = 0; i < 8; i++)
            lista.hash[lista.total * 8 + i] =
                ((uint32_t)b[i * 4] << 24) |
                ((uint32_t)b[i * 4 + 1] << 16) |
                ((uint32_t)b[i * 4 + 2] << 8) |
                (uint32_t)b[i * 4 + 3];

        lista.total++;
    }

    fclose(f);
    return lista;
}

#endif
