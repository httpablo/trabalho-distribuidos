import re
import matplotlib.pyplot as plt

# Le os tempos e speedups do resultados.txt
nomes = {"Serial": "Serial\n(1 nucleo)", "OpenMP": "OpenMP\n(16 threads)", "CUDA": "CUDA\n(RTX 4050)"}
cores = {"Serial": "#8a8f98", "OpenMP": "#3b82c4", "CUDA": "#2e9e5b"}
ordem = ["Serial", "OpenMP", "CUDA"]

tempo = {}
speedup = {}
with open("resultados.txt") as f:
    for linha in f:
        for chave in ordem:
            if chave in tempo:
                continue
            m = re.match(rf"{chave}\s*\(.*?\)\s+([\d.]+)\s*s\s+([\d.]+)x", linha.strip())
            if m:
                tempo[chave] = float(m.group(1))
                speedup[chave] = float(m.group(2))

fig, (ax1, ax2) = plt.subplots(1, 2, figsize=(11, 4.8))
fig.suptitle("Quebra de senhas no rockyou (SHA-256)", fontsize=14, fontweight="bold")

x = range(len(ordem))
ax1.bar(x, [tempo[k] for k in ordem], color=[cores[k] for k in ordem], width=0.6)
ax1.set_yscale("log")
ax1.set_ylabel("Tempo de busca (s) - escala log")
ax1.set_title("Tempo de busca")
ax1.set_xticks(list(x))
ax1.set_xticklabels([nomes[k] for k in ordem])
for i, k in enumerate(ordem):
    ax1.text(i, tempo[k], f"{tempo[k]:.2f}s", ha="center", va="bottom", fontweight="bold")
ax1.grid(axis="y", alpha=0.3)

ax2.bar(x, [speedup[k] for k in ordem], color=[cores[k] for k in ordem], width=0.6)
ax2.set_ylabel("Speedup (vezes mais rapido que o serial)")
ax2.set_title("Speedup")
ax2.set_xticks(list(x))
ax2.set_xticklabels([nomes[k] for k in ordem])
for i, k in enumerate(ordem):
    ax2.text(i, speedup[k], f"{speedup[k]:.0f}x", ha="center", va="bottom", fontweight="bold")
ax2.grid(axis="y", alpha=0.3)

fig.tight_layout(rect=[0, 0, 1, 0.95])
fig.savefig("speedup.png", dpi=150)

print("Conferencia dos numeros lidos de resultados.txt:")
for k in ordem:
    print(f"  {k:7s} tempo={tempo[k]:.2f}s  speedup={speedup[k]:.1f}x")
print("speedup.png atualizado")
