# Quebra de senhas por dicionário

Compara três versões do mesmo programa quebrando senhas por ataque de dicionário com regras:

- `serial.c` — 1 núcleo (linha de base)
- `openmp.c` — CPU multicore (OpenMP)
- `cuda.cu` — GPU (CUDA)

Dado o hash SHA-256 de uma senha, o programa testa as palavras do rockyou com 50 variações cada e compara até achar a senha.

## Baixar o rockyou.txt

O dicionário não vem no repositório (134 MB). Baixe e extraia na pasta do projeto antes de rodar:

```bash
wget https://raw.githubusercontent.com/danielmiessler/SecLists/master/Passwords/Leaked-Databases/rockyou.txt.tar.gz
tar -xzf rockyou.txt.tar.gz
```

## Compilar

```bash
make
```

Gera os binários `serial`, `openmp`, `cuda` e `teste_sha256`.

O Makefile está configurado para a máquina usada no trabalho (nvcc do CUDA 13.1 e g++-15, por causa do gcc/glibc novos do Fedora). Em outra máquina com o CUDA no PATH, o comando do CUDA pode ser apenas `nvcc -O3 cuda.cu -o cuda`.

## Rodar

```bash
./serial  rockyou.txt alvos.txt
./openmp  rockyou.txt alvos.txt
./cuda    rockyou.txt alvos.txt
```

O primeiro argumento é o dicionário; o segundo são os hashes alvo. A saída mostra cada hash, a senha encontrada e o tempo de busca.

O OpenMP aceita um terceiro argumento opcional com o número de threads:

```bash
./openmp rockyou.txt alvos.txt 4
```

## Trocar os alvos

As senhas alvo em texto ficam em `senhas_alvo.txt`. Para gerar os hashes:

```bash
./gerar_alvos.sh senhas_alvo.txt
```

Isso regenera o `alvos.txt`.

## Validar o SHA-256

```bash
./teste_sha256 Palmas2025
echo -n Palmas2025 | sha256sum
```

Os dois hashes têm que ser iguais.
