#ifndef REGRAS_H
#define REGRAS_H

#ifndef HD
#ifdef __CUDACC__
#define HD __host__ __device__
#else
#define HD
#endif
#endif

#define NUM_REGRAS 50

// Converte uma letra minúscula em maiúscula
HD static inline char maiuscula(char c)
{
    if (c >= 'a' && c <= 'z')
        return c - 32;
    return c;
}

// Troca a letra pelo caractere "leet" correspondente
HD static inline char leet(char c)
{
    if (c == 'a')
        return '@';
    if (c == 'e')
        return '3';
    if (c == 'i')
        return '1';
    if (c == 'o')
        return '0';
    if (c == 's')
        return '$';
    return c;
}

// Monta a candidata aplicando uma regra na palavra
HD static int aplicarRegra(const char *palavra, int tamanho, int regra, char *saida)
{
    // Copia a palavra original
    int n = 0;
    for (int i = 0; i < tamanho; i++)
        saida[n++] = palavra[i];

    if (regra == 0)
    {
        // original: nada a fazer
    }
    else if (regra == 1)
    {
        // primeira letra maiúscula
        if (n > 0)
            saida[0] = maiuscula(saida[0]);
    }
    else if (regra == 2)
    {
        // tudo maiúsculo
        for (int i = 0; i < n; i++)
            saida[i] = maiuscula(saida[i]);
    }
    else if (regra == 3)
    {
        // leet
        for (int i = 0; i < n; i++)
            saida[i] = leet(saida[i]);
    }
    else if (regra >= 4 && regra <= 13)
    {
        // acrescenta um dígito de 0 a 9 no fim
        saida[n++] = '0' + (regra - 4);
    }
    else if (regra >= 14 && regra <= 33)
    {
        // acrescenta um ano de 2007 a 2026 no fim
        int ano = 2007 + (regra - 14);
        saida[n++] = '0' + (ano / 1000) % 10;
        saida[n++] = '0' + (ano / 100) % 10;
        saida[n++] = '0' + (ano / 10) % 10;
        saida[n++] = '0' + ano % 10;
    }
    else if (regra >= 34 && regra <= 43)
    {
        // acrescenta um sufixo comum no fim
        const char *sufixos[10] = {"!", "123", "@", "#", "1234", "12", "007", "!@#", "321", "00"};
        const char *suf = sufixos[regra - 34];
        for (int i = 0; suf[i] != '\0'; i++)
            saida[n++] = suf[i];
    }
    else
    {
        // primeira maiúscula + sufixo
        const char *sufixos[6] = {"123", "2024", "2025", "2026", "!", "@"};
        if (n > 0)
            saida[0] = maiuscula(saida[0]);
        const char *suf = sufixos[regra - 44];
        for (int i = 0; suf[i] != '\0'; i++)
            saida[n++] = suf[i];
    }

    return n;
}

#endif
