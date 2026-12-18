"""Hipótese H1: a qualidade local da triangulação está associada ao erro?

Uso: python quality_vs_error.py [pasta_resultados]
(precisa do vertices.csv: rode o benchmark com --vertices)

Para cada estimador, mostra o erro mediano por faixa de ângulo mínimo e a
correlação de Spearman entre cada indicador de qualidade e o erro.
"""

import sys
from pathlib import Path

import matplotlib.pyplot as plt
import pandas as pd

results = Path(sys.argv[1] if len(sys.argv) > 1 else "results")
df = pd.read_csv(results / "vertices.csv")
df = df[(df.ruido == 0)]  # só irregularidade da triangulação, sem ruído

indicators = ["angulo_min", "angulo_max", "variacao_tamanho", "valencia"]

print("Correlacao de Spearman entre indicador e erro (jitter > 0, sem ruido)")
for estimator, group in df[df.jitter > 0].groupby("estimador"):
    corr = group[indicators + ["erro"]].corr(method="spearman")["erro"][indicators]
    print(f"\n{estimator}")
    print(corr.round(3).to_string())

fig, axes = plt.subplots(1, df.estimador.nunique(), figsize=(11, 4.5))
for ax, (estimator, group) in zip(axes, df.groupby("estimador")):
    bins = pd.cut(group.angulo_min, bins=range(0, 65, 5))
    for surface, s in group.groupby("superficie"):
        median = s.groupby(bins.loc[s.index], observed=True).erro.median()
        ax.semilogy([b.mid for b in median.index], median.values, "o-", label=surface)
    ax.set_title(estimator)
    ax.set_xlabel("angulo minimo vizinho (graus)")
    ax.set_ylabel("erro absoluto mediano")
    ax.grid(True, which="both", alpha=0.3)
    ax.legend()

fig.tight_layout()
out = results / "figuras"
out.mkdir(exist_ok=True)
fig.savefig(out / "qualidade_vs_erro.png", dpi=150)
print(f"\nSalvo em {out / 'qualidade_vs_erro.png'}")
