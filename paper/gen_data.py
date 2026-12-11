"""Generates the patient data of the experiments with a fixed seed (requires numpy)."""
import os
import numpy as np

os.makedirs("data", exist_ok=True)
rng = np.random.default_rng(7)
n = 100_000
age = rng.integers(18, 96, n).astype("<f8")
weight = np.round(rng.uniform(35, 180, n), 1)
creatinine = np.round(rng.uniform(0.4, 6.0, n), 2)
np.concatenate([age, weight, creatinine]).astype("<f8").tofile("data/cg.bin")
print("data/cg.bin written")
