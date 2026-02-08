import argparse
import os
import pandas as pd
import matplotlib.pyplot as plt

def ensure_dir(path: str):
    os.makedirs(path, exist_ok=True)

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--csv", default="data/results/results.csv")
    ap.add_argument("--outdir", default="report/figures")
    ap.add_argument("--variant", choices=["std", "packed"], default="std")
    args = ap.parse_args()

    df = pd.read_csv(args.csv)
    # use aggregated rows for clean plots
    agg = df[df["type"] == "agg"].copy()
    agg = agg.sort_values("prefix")
    x = agg["prefix"].astype(int).to_numpy()

    ensure_dir(args.outdir)

    if args.variant == "std":
        y = agg["mean_est_std"].astype(float).to_numpy()
        ysd = agg["sd_est_std"].astype(float).to_numpy()
        name = "std"
    else:
        y = agg["mean_est_packed"].astype(float).to_numpy()
        ysd = agg["sd_est_packed"].astype(float).to_numpy()
        name = "packed"

    # Graph 1: compare estimate vs true mean F0
    plt.figure()
    plt.plot(x, agg["mean_F0"].astype(float).to_numpy(), label="F0 (mean exact)")
    plt.plot(x, y, label=f"Nt ({name})")
    plt.xlabel("Processed prefix size (t)")
    plt.ylabel("Unique elements")
    plt.legend()
    plt.tight_layout()
    plt.savefig(os.path.join(args.outdir, f"graph1_{name}.png"), dpi=200)
    plt.close()

    # Graph 2: E(Nt) with +- sigma band
    plt.figure()
    plt.plot(x, y, label=f"E(Nt) ({name})")
    plt.fill_between(x, y - ysd, y + ysd, alpha=0.25, label="± σNt")
    plt.xlabel("Processed prefix size (t)")
    plt.ylabel("Unique elements")
    plt.legend()
    plt.tight_layout()
    plt.savefig(os.path.join(args.outdir, f"graph2_{name}.png"), dpi=200)
    plt.close()

    print("Saved plots to", args.outdir)

if __name__ == "__main__":
    main()