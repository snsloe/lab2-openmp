import pandas as pd
import matplotlib.pyplot as plt

df = pd.read_csv("experiment_results.csv")

# ускорение = t_последовательное / t_параллельное
df["Speedup_WaveNodes"]  = df["Seq_Time"] / df["WaveNodes_Time"]
df["Speedup_WaveBlocks"] = df["Seq_Time"] / df["WaveBlocks_Time"]

# Эффективность = ускорение / кол-во_потоков
df["Eff_WaveNodes"]  = df["Speedup_WaveNodes"] / df["Threads"]
df["Eff_WaveBlocks"] = df["Speedup_WaveBlocks"] / df["Threads"]

# размер 
plt.rcParams['figure.figsize'] = (15, 10)

# N=200

# 1й график время
plt.subplot(2, 2, 1)
n_val = 200
sub_df = df[df["N"] == n_val]
plt.plot(sub_df["Threads"], sub_df["WaveNodes_Time"],  marker='o', label="Волна по узлам (без блоков)", color='red')
plt.plot(sub_df["Threads"], sub_df["WaveBlocks_Time"], marker='s', label="Волна по блокам", color='green')
plt.axhline(y=sub_df["Seq_Time"].iloc[0], color='blue', linestyle='--', label="последовательный")
plt.title(f"Время выполнения (N={n_val})")
plt.xlabel("Количество потоков")
plt.ylabel("Время (сек)")
plt.xticks([1, 2, 4, 8])
plt.grid(True)
plt.legend()

# 2й график ускорение
plt.subplot(2, 2, 2)
plt.plot(sub_df["Threads"], sub_df["Speedup_WaveNodes"],  marker='o', label="Волна по узлам", color='red')
plt.plot(sub_df["Threads"], sub_df["Speedup_WaveBlocks"], marker='s', label="Волна по блокам", color='green')
plt.plot(sub_df["Threads"], sub_df["Threads"], color='gray', linestyle=':', label="Идеальное ускорение (S=p)")
plt.title(f"Ускорение (N={n_val})")
plt.xlabel("Количество потоков")
plt.ylabel("Ускорение (S)")
plt.xticks([1, 2, 4, 8])
plt.grid(True)
plt.legend()

# 3й гравик эффективность
plt.subplot(2, 2, 3)
plt.plot(sub_df["Threads"], sub_df["Eff_WaveNodes"],  marker='o', label="Волна по узлам", color='red')
plt.plot(sub_df["Threads"], sub_df["Eff_WaveBlocks"], marker='s', label="волна по блокам", color='green')
plt.title(f"Эффективность (N={n_val})")
plt.xlabel("Количество потоков")
plt.ylabel("Эффективность (E)")
plt.ylim(0, 1.2)
plt.xticks([1, 2, 4, 8])
plt.grid(True)
plt.legend()

# 4й график про влияние размера сетки N (возьмем на 8 потоках)
plt.subplot(2, 2, 4)
sub_df_t8 = df[df["Threads"] == 8]
plt.plot(sub_df_t8["N"], sub_df_t8["WaveBlocks_Time"], marker='s', label="Волна по блокам (8 потоков)", color='green')
# последовательное время для каждого N (одинаковое для всех потоков)
seq_df = df.drop_duplicates(subset=["N"])
plt.plot(seq_df["N"], seq_df["Seq_Time"], marker='x', label="последовательный", color='blue')
plt.title("Зависимость времени от размера сетки (N)")
plt.xlabel("Размер сетки (N)")
plt.ylabel("Время (сек)")
plt.grid(True)
plt.legend()

plt.tight_layout()
plt.savefig("graphs.png", dpi=300)
print("Графики сохранены в файл graphs.png")