"""Convergência: erro x tamanho médio da aresta h (malhas sem perturbação).

Uso: python convergence.py [pasta_resultados]

A inclinação da reta no gráfico log-log é a ordem de convergência
(ex.: inclinação 2 -> erro cai 4x quando h cai pela metade).
"""

import sys
from pathlib import Path

import matplotlib.pyplot as plt
import numpy as np
import pandas as pd

results = Path(sys.argv[1] if len(sys.argv) > 1 else "results")
df = pd.read_csv(results / "summary.csv")
regular = df[(df.jitter == 0) & (df.ruido == 0)]

fig, axes = plt.subplots(1, 2, figsize=(11, 4.5))

for ax, (quantity, group) in zip(axes, regular.groupby("grandeza")):
    for (surface, estimator), runs in group.groupby(["superficie", "estimador"]):
        runs = runs.sort_values("h")
        ax.loglog(runs.h, runs.rmse, "o-", label=f"{surface}")

        # Ordem de convergência estimada pelos dois níveis mais finos
        fine = runs.head(2)
        if len(fine) == 2 and (fine.rmse > 0).all():
            slope = np.diff(np.log(fine.rmse)) / np.diff(np.log(fine.h))
            print(f"{quantity} {estimator:24s} {surface:10s} ordem ~ {slope[0]:.2f}")

    ax.set_title(f"{quantity} ({group.estimador.iloc[0]})")
    ax.set_xlabel("h (aresta média)")
    ax.set_ylabel("RMSE")
    ax.grid(True, which="both", alpha=0.3)
    ax.legend()

fig.tight_layout()
out = results / "figuras"
out.mkdir(exist_ok=True)
fig.savefig(out / "convergencia.png", dpi=150)
print(f"Salvo em {out / 'convergencia.png'}")
