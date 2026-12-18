"""Robustez: erro x intensidade da perturbação, num nível de refinamento fixo.

Uso: python robustness.py [pasta_resultados] [nivel]
"""

import sys
from pathlib import Path

import matplotlib.pyplot as plt
import pandas as pd

results = Path(sys.argv[1] if len(sys.argv) > 1 else "results")
level = int(sys.argv[2]) if len(sys.argv) > 2 else 4

df = pd.read_csv(results / "summary.csv")
df = df[df.nivel == level]

fig, axes = plt.subplots(2, 2, figsize=(11, 8))

# Linha de cima: jitter tangencial (sem ruído). Linha de baixo: ruído normal (sem jitter).
for row, (column, fixed, label) in enumerate([("jitter", "ruido", "jitter tangencial (x h)"),
                                              ("ruido", "jitter", "ruido normal (x h)")]):
    subset = df[df[fixed] == 0]
    for col, (quantity, group) in enumerate(subset.groupby("grandeza")):
        ax = axes[row][col]
        for surface, runs in group.groupby("superficie"):
            runs = runs.sort_values(column)
            ax.semilogy(runs[column], runs.rmse, "o-", label=surface)
        ax.set_title(f"{quantity} ({group.estimador.iloc[0]}), nivel {level}")
        ax.set_xlabel(label)
        ax.set_ylabel("RMSE")
        ax.grid(True, which="both", alpha=0.3)
        ax.legend()

fig.tight_layout()
out = results / "figuras"
out.mkdir(exist_ok=True)
fig.savefig(out / "robustez.png", dpi=150)
print(f"Salvo em {out / 'robustez.png'}")
