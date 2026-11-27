#!/bin/bash
# Gera alvos.txt com o SHA-256 de cada senha do arquivo informado.
# Uso: ./gerar_alvos.sh senhas_alvo.txt

arquivo="$1"
if [ -z "$arquivo" ]; then
    echo "Uso: $0 <arquivo_de_senhas>"
    exit 1
fi

> alvos.txt
while IFS= read -r senha || [ -n "$senha" ]; do
    [ -z "$senha" ] && continue
    echo -n "$senha" | sha256sum | cut -d' ' -f1 >> alvos.txt
done < "$arquivo"

echo "alvos.txt gerado com $(wc -l < alvos.txt) alvo(s)."
