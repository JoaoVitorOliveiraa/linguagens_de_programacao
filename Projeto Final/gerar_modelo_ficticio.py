# ============================================================
# Arquivo:   gerar_modelo_ficticio.py
# Descricao: Gera um modelo FICTICIO (RandomForestRegressor
#            treinado com dados aleatorios) e os 5
#            transformadores usados por motor_preditivo.py,
#            apenas para testar o sistema de ponta a ponta
#            quando o modelo real ainda nao estiver disponivel.
#
# Uso:
#     python gerar_modelo_ficticio.py               (nao sobrescreve .pkl existentes)
#     python gerar_modelo_ficticio.py --sobrescrever
#
# Para usar o modelo REAL: rode treinamento_modelo.py (que salva os
# mesmos 6 arquivos com os mesmos nomes) ou copie os .pkl reais
# para esta pasta. O C++ e o motor_preditivo.py nao mudam.
# ============================================================

import os
import sys

import joblib
import numpy as np
import pandas as pd
from sklearn.decomposition import PCA
from sklearn.ensemble import RandomForestRegressor
from sklearn.preprocessing import OneHotEncoder, OrdinalEncoder, PowerTransformer, StandardScaler

DIRETORIO_BASE = os.path.dirname(os.path.abspath(__file__))

ARQUIVOS = {
    'modelo': 'melhor_modelo_otimizado.pkl',
    'encoder': 'encoder.pkl',
    'ordinal': 'ordinal_encoder.pkl',
    'power': 'power.pkl',
    'scaler': 'scaler.pkl',
    'pca': 'pca.pkl',
}

# Mesmas colunas e categorias do personal_finance_tracker_dataset.csv.
CATEGORIAS = ['Rent', 'Groceries', 'Utilities', 'Transportation', 'Healthcare',
              'Insurance', 'Education', 'Entertainment', 'Dining Out', 'Investments']
COLS_NOMINAIS = ['financial_scenario', 'income_type', 'category', 'cash_flow_status']
COLS_ORDINAIS = ['financial_stress_level']
COLS_CAUDA_LONGA = ['investment_amount', 'emergency_fund', 'rent_or_mortgage']
COLS_NORMAIS = [
    'monthly_income', 'credit_score', 'debt_to_income_ratio', 'loan_payment',
    'subscription_services', 'transaction_count', 'financial_advice_score',
    'savings_rate', 'budget_goal', 'fraud_flag'
]


def gerar_dados_aleatorios(n, gerador):
    """Cria um DataFrame aleatorio com as 18 features e o alvo (gasto mensal)."""
    renda = gerador.uniform(1000, 15000, n)
    dados = pd.DataFrame({
        'monthly_income': renda,
        'credit_score': gerador.uniform(300, 850, n),
        'debt_to_income_ratio': gerador.uniform(0.1, 0.6, n),
        'loan_payment': renda * gerador.uniform(0.0, 0.25, n),
        'subscription_services': gerador.integers(0, 10, n),
        'transaction_count': gerador.integers(10, 120, n),
        'financial_advice_score': gerador.uniform(0, 100, n),
        'savings_rate': gerador.uniform(0.05, 0.4, n),
        'budget_goal': renda * gerador.uniform(0.5, 1.0, n),
        'fraud_flag': gerador.integers(0, 2, n),
        'investment_amount': renda * gerador.exponential(0.1, n),
        'emergency_fund': renda * gerador.exponential(0.3, n),
        'rent_or_mortgage': renda * gerador.uniform(0.1, 0.5, n),
        'financial_scenario': gerador.choice(['normal', 'inflation', 'recession'], n),
        'income_type': gerador.choice(['Salary', 'Freelance', 'Mixed'], n),
        'category': gerador.choice(CATEGORIAS, n),
        'cash_flow_status': gerador.choice(['Positive', 'Negative', 'Neutral'], n),
        'financial_stress_level': gerador.choice(['Low', 'Medium', 'High'], n),
    })
    # Alvo ficticio: gasto proporcional a renda com ruido.
    alvo = 0.6 * renda + dados['rent_or_mortgage'] + gerador.normal(0, 300, n)
    return dados, alvo


def main():
    sobrescrever = '--sobrescrever' in sys.argv
    caminho_modelo = os.path.join(DIRETORIO_BASE, ARQUIVOS['modelo'])

    if os.path.exists(caminho_modelo) and not sobrescrever:
        print(f"[INFO] {ARQUIVOS['modelo']} ja existe e NAO foi alterado.")
        print("       Use --sobrescrever para substitui-lo por um modelo ficticio.")
        return

    gerador = np.random.default_rng(30)
    X, y = gerar_dados_aleatorios(2000, gerador)

    # Mesmo pipeline de pre-processamento do treinamento_modelo.py.
    # Saida densa, como no modelo real (o parametro mudou de nome no scikit-learn 1.2).
    try:
        encoder = OneHotEncoder(sparse_output=False, handle_unknown='ignore')
    except TypeError:
        encoder = OneHotEncoder(sparse=False, handle_unknown='ignore')
    df_nom = pd.DataFrame(encoder.fit_transform(X[COLS_NOMINAIS]),
                          columns=encoder.get_feature_names_out(COLS_NOMINAIS))

    ordinal = OrdinalEncoder(categories=[['Low', 'Medium', 'High']])
    df_ord = pd.DataFrame(ordinal.fit_transform(X[COLS_ORDINAIS]).astype(float), columns=COLS_ORDINAIS)

    power = PowerTransformer(method='yeo-johnson')
    X_power = power.fit_transform(X[COLS_CAUDA_LONGA])

    scaler = StandardScaler()
    X_scaled = scaler.fit_transform(pd.concat([X[COLS_NORMAIS], df_ord, df_nom], axis=1))

    pca = PCA(n_components=0.95)
    X_pca = pca.fit_transform(np.hstack((X_scaled, X_power)))

    modelo = RandomForestRegressor(n_estimators=100, max_depth=10, random_state=30, n_jobs=-1)
    modelo.fit(X_pca, y)

    objetos = {'modelo': modelo, 'encoder': encoder, 'ordinal': ordinal,
               'power': power, 'scaler': scaler, 'pca': pca}
    for chave, objeto in objetos.items():
        joblib.dump(objeto, os.path.join(DIRETORIO_BASE, ARQUIVOS[chave]))
        print(f"[INFO] Salvo: {ARQUIVOS[chave]}")

    print("\n[INFO] Modelo FICTICIO gerado. As previsoes nao tem valor real;")
    print("       substitua os .pkl pelos gerados em treinamento_modelo.py.")


if __name__ == '__main__':
    main()
