# =====================================================================
# Importação das bibliotecas.
# =====================================================================

import numpy as np
import seaborn as sns
import matplotlib.pyplot as plt
from sklearn.decomposition import PCA
from scipy.stats import pearsonr, kendalltau, spearmanr
from sklearn.metrics import mean_squared_error, r2_score
from sklearn.model_selection import GridSearchCV, KFold, cross_val_score

# =====================================================================
# Declaração das funções.
# =====================================================================

def mostrar_grafico():
    """Mostra a figura atual (sem janela, só fecha)."""
    if plt.get_backend().lower() == 'agg':
        plt.close()
    else:
        plt.show()


def mostrar_figura_rolavel(fig, titulo="Figura"):
    """Exibe a figura em uma janela com rolagem vertical."""
    if plt.get_backend().lower() == 'agg':
        return

    import tkinter as tk
    from matplotlib.backends.backend_tkagg import FigureCanvasTkAgg

    janela = tk.Tk()
    janela.title(titulo)

    # Área com barra de rolagem.
    area = tk.Canvas(janela, highlightthickness=0)
    barra = tk.Scrollbar(janela, orient="vertical", command=area.yview)
    area.configure(yscrollcommand=barra.set)
    barra.pack(side="right", fill="y")
    area.pack(side="left", fill="both", expand=True)

    quadro = tk.Frame(area)
    area.create_window((0, 0), window=quadro, anchor="nw")

    # Desenha a figura no tamanho definido em figsize.
    canvas_fig = FigureCanvasTkAgg(fig, master=quadro)
    fig.tight_layout(h_pad=2.0)
    canvas_fig.draw()
    widget = canvas_fig.get_tk_widget()
    widget.pack()

    # Ajusta a área de rolagem e o tamanho da janela à tela.
    quadro.update_idletasks()
    area.configure(scrollregion=area.bbox("all"))
    largura = widget.winfo_reqwidth() + barra.winfo_reqwidth()
    altura = min(widget.winfo_reqheight(), janela.winfo_screenheight() - 120)
    janela.geometry(f"{largura}x{altura}+20+20")

    # Rolagem pela roda do mouse.
    janela.bind_all("<MouseWheel>",
                    lambda e: area.yview_scroll(int(-e.delta / 120) or (-1 if e.delta > 0 else 1), "units"))
    janela.bind_all("<Button-4>", lambda e: area.yview_scroll(-1, "units"))
    janela.bind_all("<Button-5>", lambda e: area.yview_scroll(1, "units"))

    # Fechou a janela, o treinamento continua.
    janela.protocol("WM_DELETE_WINDOW", janela.quit)
    janela.mainloop()
    janela.destroy()


def show_correlations(data, target, columns=False):
    """Correlação (Pearson, Kendall e Spearman) de cada coluna com o alvo."""
    
    if columns:
        columns_list = columns

    else:
        columns_list = list(data.columns)

    print(" ")
    print("COMPARAÇÃO DE CORRELAÇÃO COM O ALVO:", target)
    print(" ")
    print(f"{'Variável':<33} {'Pearson':<12} {'P-Value':<10} {'Kendall':<12} {'P-Value':<10} {'Spearman':<12} {'P-Value'}")
    print("-" * 102)

    for column in columns_list:
        coef_pearsonr, p_value_pearsonr = pearsonr(data[column], data[target])
        coef_kendalltau, p_value_kendalltau = kendalltau(data[column], data[target])
        coef_spearmanr, p_value_spearmanr = spearmanr(data[column], data[target])
        print(f"{column:<30} {coef_pearsonr:10.4f} {p_value_pearsonr:12.5f} {coef_kendalltau:10.4f} {p_value_kendalltau:12.5f} {coef_spearmanr:10.4f} {p_value_spearmanr:12.5f} ")
        
        
def show_correlation_matrix(data, method='spearman'):
    """
    Exibe a matriz de correlação entre as variáveis do conjunto de dados.
    """
    
    # Calculando matriz de correlação (Spearman por padrão).
    corr_matrix = data.corr(method=method)
    
    # Gerando o heatmap.
    plt.figure(figsize=(12, 12))
    heatmap = sns.heatmap(
        corr_matrix,
        annot=True,
        fmt=".2f",
        cmap='coolwarm',
        center=0,
        vmin=-1,
        vmax=1,
        linewidths=.5,
        square=True
    )
    
    # Ajustando título e labels.
    plt.title(f'Matriz de Correlação ({method.title()})', fontsize=14, pad=20)
    heatmap.set_xticklabels(
        heatmap.get_xticklabels(),
        rotation=45,
        horizontalalignment='right'
    )
    
    # Mostrando o gráfico.
    plt.tight_layout()
    mostrar_grafico()
    
    
def exibir_histogramas(df, bins=30, n_colunas_grade=3, colunas=None):
    """Histogramas das colunas numéricas, numa figura só."""
    
    # Sem colunas, usa todas as numéricas.
    if colunas is None:
        colunas = df.select_dtypes(include=np.number).columns.tolist()

    n_colunas_plotadas = len(colunas)
    n_linhas_grade = int(np.ceil(n_colunas_plotadas / n_colunas_grade))

    from matplotlib.figure import Figure
    fig = Figure(figsize=(6 * n_colunas_grade, 4 * n_linhas_grade), dpi=90)

    for i, coluna in enumerate(colunas):
        ax = fig.add_subplot(n_linhas_grade, n_colunas_grade, i + 1)
        ax.hist(df[coluna].dropna(), bins=bins, color='skyblue', edgecolor='black')
        ax.set_title(coluna)
        ax.set_xlabel("Valor")
        ax.set_ylabel("Frequência")

    mostrar_figura_rolavel(fig, titulo="Histogramas das variáveis")


def aplicar_pca(X_train, X_test, n_componentes=0.95):
    """PCA ajustado no treino. Mostra os gráficos de variância explicada."""
    # 1. Fit só no treino
    pca = PCA(n_components=n_componentes)
    X_train_pca = pca.fit_transform(X_train)
    X_test_pca = pca.transform(X_test)

    var_explicada = pca.explained_variance_ratio_

    # 2. Gráfico da variância explicada por componente
    plt.figure(figsize=(10, 5))
    plt.bar(range(1, len(var_explicada) + 1), var_explicada, alpha=0.7)
    plt.ylabel('Variância explicada %')
    plt.xlabel('Componentes do PCA')
    plt.title('Variância explicada por componente')
    plt.grid(True)
    mostrar_grafico()

    # 3. Gráfico da variância acumulada
    plt.figure(figsize=(10, 5))
    plt.plot(range(1, len(var_explicada) + 1), np.cumsum(var_explicada),
             marker='o', color='brown')
    plt.ylabel('Variância explicada acumulada %')
    plt.xlabel('Número de componentes do PCA')
    plt.title('Soma acumulada da variância explicada')
    plt.grid(True)
    plt.axhline(y=0.95, color='r', linestyle='--', label='95% de variância')
    plt.legend()
    mostrar_grafico()

    return X_train_pca, X_test_pca, pca


def otimizar_e_comparar_modelos(configuracoes, X_train, y_train, X_test, y_test,
                                 cv_folds=5, scoring='neg_root_mean_squared_error'):
    """
    GridSearchCV + K-Fold em cada modelo, avalia no teste e mostra a tabela.
    configuracoes: {"Nome": {"modelo": ..., "grade": {param: [valores]}}}
    """

    cv = KFold(n_splits=cv_folds, shuffle=True, random_state=30)
    resultados = {}

    print(" ")
    print("OTIMIZAÇÃO DE HIPERPARÂMETROS")
    print(" ")

    # 1) Otimização e treino final.
    for nome, cfg in configuracoes.items():
        modelo = cfg["modelo"]
        grade = cfg["grade"]

        print(f"[{nome}]")

        # Sem grade (ex: LinearRegression)
        if not grade:
            print("  - Sem hiperparâmetros — treinando direto.")
            modelo.fit(X_train, y_train)

            scores_cv = cross_val_score(modelo, X_train, y_train,
                                        cv=cv, scoring=scoring)
            rmse_cv = -scores_cv.mean()
            melhores_params = {}
            melhor_modelo = modelo

        else:
            n_combinacoes = int(np.prod([len(v) for v in grade.values()]))
            print(f"  - Testando {n_combinacoes} combinações x {cv_folds} folds...")

            grid = GridSearchCV(
                estimator=modelo,
                param_grid=grade,
                cv=cv,
                scoring=scoring,
                n_jobs=-1,
                verbose=0,
                refit=True,
            )
            grid.fit(X_train, y_train)

            melhor_modelo = grid.best_estimator_
            melhores_params = grid.best_params_
            rmse_cv = -grid.best_score_

        # Avaliação no teste
        previsoes = melhor_modelo.predict(X_test)
        rmse_teste = np.sqrt(mean_squared_error(y_test, previsoes))
        r2_teste = r2_score(y_test, previsoes)

        resultados[nome] = {
            "melhor_modelo": melhor_modelo,
            "melhores_params": melhores_params,
            "rmse_cv": rmse_cv,
            "rmse_teste": rmse_teste,
            "r2_teste": r2_teste,
        }

        print(f"  - Melhores parâmetros: {melhores_params or '(nenhum)'}")
        print(f"  - RMSE (CV):    R$ {rmse_cv:.2f}")
        print(f"  - RMSE (teste): R$ {rmse_teste:.2f}")
        print(f"  - R²   (teste):    {r2_teste:.4f}")
        print(" ")

    # 2) Tabela comparativa.
    ordenados = sorted(resultados.items(), key=lambda x: x[1]["rmse_teste"])

    print(" ")
    print("COMPARAÇÃO DE MODELOS OTIMIZADOS (ordenado por RMSE de teste)")
    print(" ")
    print(f"{'Modelo':<28} {'RMSE (teste)':>14} {'R² (teste)':>12} "
          f"{'RMSE (CV)':>13} {'Melhores Parâmetros'}")
    print("-" * 130)

    for nome, res in ordenados:
        params_str = ", ".join(
            f"{k}={v}" for k, v in res["melhores_params"].items()
        ) if res["melhores_params"] else "(nenhum)"

        print(f"{nome:<28} "
              f"R$ {res['rmse_teste']:>10.2f}   "
              f"{res['r2_teste']:>10.4f}   "
              f"R$ {res['rmse_cv']:>8.2f}   "
              f"{params_str}")

    print("-" * 130)

    melhor_nome = ordenados[0][0]
    print(f"\nMelhor modelo: {melhor_nome}")
    print(f"  RMSE (teste): R$ {ordenados[0][1]['rmse_teste']:.2f}")
    print(f"  R²   (teste): {ordenados[0][1]['r2_teste']:.4f}")

    return resultados