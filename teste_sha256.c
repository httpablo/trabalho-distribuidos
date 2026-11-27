#include <stdio.h>
#include <string.h>
#include "sha256.h"

// valida o SHA-256 comparando com o sha256sum do sistema.
// Uso: ./teste_sha256 Palmas2025
int main(int argc, char *argv[])
{
    if (argc < 2)
    {
        printf("Uso: %s <senha>\n", argv[0]);
        return 1;
    }

    const char *senha = argv[1];
    int tamanho = strlen(senha);
    if (tamanho > 55)
    {
        printf("Senha muito longa (máximo 55 bytes)\n");
        return 1;
    }

    unsigned char hash[32];
    sha256((const unsigned char *)senha, tamanho, hash);

    // Imprime em hexadecimal, no mesmo formato do sha256sum
    for (int i = 0; i < 32; i++)
        printf("%02x", hash[i]);
    printf("\n");

    return 0;
}
