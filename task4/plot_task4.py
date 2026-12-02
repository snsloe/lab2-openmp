import pandas as pd
import matplotlib.pyplot as plt

# настройка шрифтов для русского языка
plt.rcParams['font.family'] = 'sans-serif'
plt.rcParams['font.sans-serif'] = ['DejaVu Sans', 'Arial', 'Liberation Sans']
plt.rcParams['axes.unicode_minus'] = False

df = pd.read_csv("task4_results.csv")

# размер 
plt.rcParams['figure.figsize'] = (15, 10)

# возьмем максимальное N для графиков времени и ускорения
n_val = 1000000

# 1й график время (N=1000000)
plt.subplot(2, 2, 1)
sub_df = df[df["N"] == n_val]
mcg = sub_df[sub_df["Type"] == "MCG59"]
sob = sub_df[sub_df["Type"] == "Sobol"]

plt.plot(mcg["Threads"], mcg["Time"], marker='o', label="MCG59 (псевдослучайные)", color='red')
plt.plot(sob["Threads"], sob["Time"], marker='s', label="Соболь (квазислучайные)", color='green')
plt.title(f"Время выполнения (N={n_val})")
plt.xlabel("Количество потоков")
plt.ylabel("Время (сек)")
plt.xticks([1, 2, 4, 8])
plt.grid(True)
plt.legend()

# 2й график ускорение (N=1000000)
plt.subplot(2, 2, 2)
# ускорение = t_1_поток / t_p_потоков
t1_mcg = mcg[mcg["Threads"] == 1]["Time"].values[0]
t1_sob = sob[sob["Threads"] == 1]["Time"].values[0]

plt.plot(mcg["Threads"], t1_mcg / mcg["Time"], marker='o', label="MCG59", color='red')
plt.plot(sob["Threads"], t1_sob / sob["Time"], marker='s', label="Соболь", color='green')
plt.plot(mcg["Threads"], mcg["Threads"], color='gray', linestyle=':', label="Идеальное ускорение (S=p)")
plt.title(f"Ускорение (N={n_val})")
plt.xlabel("Количество потоков")
plt.ylabel("Ускорение (S)")
plt.xticks([1, 2, 4, 8])
plt.grid(True)
plt.legend()

# 3й график точность (1 поток)
plt.subplot(2, 2, 3)
sub_df_t1 = df[df["Threads"] == 1]
mcg_t1 = sub_df_t1[sub_df_t1["Type"] == "MCG59"]
sob_t1 = sub_df_t1[sub_df_t1["Type"] == "Sobol"]

plt.plot(mcg_t1["N"], mcg_t1["Error"], marker='o', label="MCG59", color='red')
plt.plot(sob_t1["N"], sob_t1["Error"], marker='s', label="Соболь", color='green')
plt.title("Сравнение точности (1 поток)")
plt.xlabel("Количество итераций (N)")
plt.ylabel("Абсолютная ошибка")
plt.xscale('log')
plt.yscale('log')
plt.grid(True, which="both", ls="--")
plt.legend()

# 4й график про влияние N (возьмем на 4 потоках)
plt.subplot(2, 2, 4)
sub_df_t4 = df[df["Threads"] == 4]
mcg_t4 = sub_df_t4[sub_df_t4["Type"] == "MCG59"]
sob_t4 = sub_df_t4[sub_df_t4["Type"] == "Sobol"]

plt.plot(mcg_t4["N"], mcg_t4["Time"], marker='o', label="MCG59 (4 потока)", color='red')
plt.plot(sob_t4["N"], sob_t4["Time"], marker='s', label="Соболь (4 потока)", color='green')
plt.title("Зависимость времени от N")
plt.xlabel("Размер выборки (N)")
plt.ylabel("Время (сек)")
plt.xscale('log')
plt.grid(True, which="both", ls="--")
plt.legend()

plt.tight_layout()
plt.savefig("task4_graphs.png", dpi=300)
print("Графики сохранены в файл task4_graphs.png")