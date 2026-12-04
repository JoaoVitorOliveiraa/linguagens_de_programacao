# ============================================================
# Arquivo:   motor_preditivo.py
# Descricao: Chamado pelo C++. Compara a Regressao Linear
#            Simples com o modelo de ML.
# Entrada: "campos do perfil|mes1:gasto1;mes2:gasto2;..."
#          (5 ou 19 campos). Os gastos sao do mesmo cliente ate o
#          mes do perfil escolhido; mes = ano*12 + mes.
# ============================================================

import os

import joblib
import numpy as np
import pandas as pd

# Pasta deste arquivo (onde estao os .pkl).
DIRETORIO_BASE = os.path.dirname(os.path.abspath(__file__))


def _caminho(nome_arquivo):
    return os.path.join(DIRETORIO_BASE, nome_arquivo)


# Carrega o modelo e os transformadores ao importar o modulo.
try:
    MODELO = joblib.load(_caminho('melhor_modelo_otimizado.pkl'))
    ENCODER = joblib.load(_caminho('encoder.pkl'))
    ORDINAL = joblib.load(_caminho('ordinal_encoder.pkl'))
    POWER = joblib.load(_caminho('power.pkl'))
    SCALER = joblib.load(_caminho('scaler.pkl'))
    PCA = joblib.load(_caminho('pca.pkl'))
    ERRO_CARREGAMENTO = None
except FileNotFoundError as e:
    MODELO = None
    ERRO_CARREGAMENTO = (
        f"arquivo nao encontrado: {os.path.basename(str(e.filename))}. "
        "Coloque os .pkl nesta pasta ou rode treinamento_modelo.py."
    )
except Exception as e:
    MODELO = None
    try:
        import sklearn
        versao_sklearn = sklearn.__version__
    except Exception:
        versao_sklearn = "nao instalado"
    ERRO_CARREGAMENTO = (
        f"{type(e).__name__}: {e} "
        f"(scikit-learn instalado: {versao_sklearn}; os .pkl do repositorio foram salvos com o 1.2.2). "
        "Rode treinamento_modelo.py para gerar os .pkl com a sua versao."
    )

# Colunas do pre-processamento (iguais ao treinamento_modelo.py).
COLS_NOMINAIS = ['financial_scenario', 'income_type', 'category', 'cash_flow_status']
COLS_ORDINAIS = ['financial_stress_level']
COLS_CAUDA_LONGA = ['investment_amount', 'emergency_fund', 'rent_or_mortgage']
COLS_NORMAIS = [
    'monthly_income', 'credit_score', 'debt_to_income_ratio', 'loan_payment',
    'subscription_services', 'transaction_count', 'financial_advice_score',
    'savings_rate', 'budget_goal', 'fraud_flag'
]

QTD_CAMPOS_SIMPLIFICADO = 5
QTD_CAMPOS_DETALHADO = 19


# Regressao Linear Simples com o historico de UM cliente
# (x = mes, contado a partir do 1o mes dele = 1; y = gasto).
# Retorna a previsao do mes seguinte ao ultimo, a e b
# (None com menos de 2 meses).
def calcular_regressao_linear(meses, gastos):
    n = len(gastos)
    if n < 2:
        return None, 0.0, 0.0

    x = np.array(meses, dtype=float) - meses[0] + 1
    y = np.array(gastos, dtype=float)

    soma_x = np.sum(x)
    soma_y = np.sum(y)
    soma_xy = np.sum(x * y)
    soma_x2 = np.sum(x * x)

    denominador = n * soma_x2 - soma_x ** 2

    a = (n * soma_xy - soma_x * soma_y) / denominador
    b = (soma_y - a * soma_x) / n
    proximo_x = x[-1] + 1
    previsao_rl = max(0.0, float(a * proximo_x + b))

    return previsao_rl, float(a), float(b)


# Modo simplificado: estima o que falta a partir da renda.
def _estimar_perfil_simplificado(renda, score, categoria, estresse):
    return {
        'monthly_income': renda,
        'credit_score': score,
        'savings_rate': 0.1,
        'budget_goal': renda * 0.8,
        'financial_scenario': 'normal',
        'debt_to_income_ratio': 0.3,
        'loan_payment': renda * 0.1,
        'investment_amount': renda * 0.05,
        'subscription_services': 3,
        'emergency_fund': 1000.0,
        'transaction_count': 30,
        'fraud_flag': 0,
        'income_type': 'Salary',
        'rent_or_mortgage': renda * 0.3,
        'category': categoria,
        'cash_flow_status': 'Positive',
        'financial_advice_score': 50.0,
        'financial_stress_level': estresse,
    }


# Retorna o DataFrame do modelo e o gasto atual.
def _montar_perfil(partes):
    renda = float(partes[0])
    gasto_atual = float(partes[1])
    score = float(partes[2])
    categoria = partes[3].strip()
    estresse = partes[4].strip()

    if len(partes) == QTD_CAMPOS_SIMPLIFICADO:
        perfil = _estimar_perfil_simplificado(renda, score, categoria, estresse)
    else:
        perfil = {
            'monthly_income': renda,
            'credit_score': score,
            'savings_rate': float(partes[5]),
            'budget_goal': float(partes[6]),
            'financial_scenario': partes[7].strip(),
            'debt_to_income_ratio': float(partes[8]),
            'loan_payment': float(partes[9]),
            'investment_amount': float(partes[10]),
            'subscription_services': int(float(partes[11])),
            'emergency_fund': float(partes[12]),
            'transaction_count': int(float(partes[13])),
            'income_type': partes[14].strip(),
            'rent_or_mortgage': float(partes[15]),
            'cash_flow_status': partes[16].strip(),
            'financial_advice_score': float(partes[17]),
            'fraud_flag': int(float(partes[18])),
            'category': categoria,
            'financial_stress_level': estresse,
        }

    return pd.DataFrame([perfil]), gasto_atual


# Confere as categorias nos encoders. Retorna o erro ou None.
def _validar_categorias(dados):
    for coluna, categorias in zip(COLS_NOMINAIS, ENCODER.categories_):
        valor = dados.at[0, coluna]
        if valor not in list(categorias):
            return f"valor '{valor}' invalido para '{coluna}'. Aceitos: {', '.join(map(str, categorias))}"

    niveis = list(ORDINAL.categories_[0])
    valor = dados.at[0, COLS_ORDINAIS[0]]
    if valor not in niveis:
        return f"nivel de estresse '{valor}' invalido. Aceitos: {', '.join(niveis)}"
    return None


# Aplica os transformadores e o modelo de ML.
def _prever_ml(dados):
    enc_nom = ENCODER.transform(dados[COLS_NOMINAIS])
    df_nom = pd.DataFrame(enc_nom, columns=ENCODER.get_feature_names_out(COLS_NOMINAIS))

    enc_ord = ORDINAL.transform(dados[COLS_ORDINAIS]).astype(float)
    df_ord = pd.DataFrame(enc_ord, columns=COLS_ORDINAIS)

    enc_power = POWER.transform(dados[COLS_CAUDA_LONGA])

    df_para_escalar = pd.concat([dados[COLS_NORMAIS], df_ord, df_nom], axis=1)
    enc_scaled = SCALER.transform(df_para_escalar)

    df_final = np.hstack((enc_scaled, enc_power))
    final_pca = PCA.transform(df_final)

    return float(max(0.0, MODELO.predict(final_pca)[0]))


# Margem da tendencia: variacao menor que 2% do gasto de referencia conta como estavel.
MARGEM_TENDENCIA = 0.02


# Retorna ALTA, QUEDA ou ESTAVEL comparando a previsao com o gasto de referencia.
def _texto_tendencia(previsao, referencia):
    diferenca = previsao - referencia
    margem = MARGEM_TENDENCIA * abs(referencia)
    if diferenca > margem:
        return "ALTA", f"ALTA (+ R$ {diferenca:.2f})"
    if diferenca < -margem:
        return "QUEDA", f"QUEDA (- R$ {abs(diferenca):.2f})"
    sinal = "+" if diferenca >= 0 else "-"
    return "ESTAVEL", f"ESTAVEL ({sinal} R$ {abs(diferenca):.2f}, dentro da margem de 2%)"


# Chamada pelo C++. Erros voltam como "[ERRO] ...".
def prever(dados_str):
    if MODELO is None:
        return f"  [ERRO] Nao foi possivel carregar o modelo/transformadores. Detalhe: {ERRO_CARREGAMENTO}"

    try:
        # Separa o perfil do historico.
        str_perfil, _, str_historico = dados_str.partition('|')
        partes = str_perfil.split(',')

        if len(partes) not in (QTD_CAMPOS_SIMPLIFICADO, QTD_CAMPOS_DETALHADO):
            return (f"  [ERRO] Quantidade de campos invalida: {len(partes)} "
                    f"(esperado {QTD_CAMPOS_SIMPLIFICADO} ou {QTD_CAMPOS_DETALHADO}).")

        dados, gasto_atual = _montar_perfil(partes)

        erro = _validar_categorias(dados)
        if erro is not None:
            return f"  [ERRO] {erro}"

        # Previsao do ML
        previsao_ml = _prever_ml(dados)
        tendencia_curta, tendencia_ml = _texto_tendencia(previsao_ml, gasto_atual)

        # Previsao da Regressao Linear
        # Historico do cliente: pares "mes:gasto".
        meses, historico = [], []
        for item in str_historico.split(';'):
            if item.strip() != "":
                mes, gasto = item.split(':')
                meses.append(int(mes))
                historico.append(float(gasto))
        previsao_rl, _, _ = calcular_regressao_linear(meses, historico)

        if previsao_rl is not None:
            _, tendencia_rl = _texto_tendencia(previsao_rl, historico[-1])
            linha_rl = (
                f"  Regressao Linear Simples : R$ {previsao_rl:.2f}\n"
                f"  Tendencia (Reg. Linear)  : {tendencia_rl}\n"
                f"  Diferenca (ML - Reg.Lin) : R$ {previsao_ml - previsao_rl:+.2f}"
            )
            resumo_rl = f"{previsao_rl:.2f}"
        else:
            linha_rl = (
                "  Regressao Linear Simples : Indisponivel "
                "(o cliente precisa de ao menos 2 meses cadastrados ate este)"
            )
            resumo_rl = "N/D"

        # Relatorio
        modo = "Simplificado" if len(partes) == QTD_CAMPOS_SIMPLIFICADO else "Detalhado"
        relatorio = (
            "  ======================================================================\n"
            "  COMPARATIVO PREDITIVO DE GASTOS (PYTHON + MACHINE LEARNING)\n"
            "  ======================================================================\n"
            f"  Modo do Perfil           : {modo}\n"
            f"  Gasto Historico Base     : R$ {gasto_atual:.2f}\n"
            f"  Meses do Cliente (RL)    : {len(historico)}\n"
            f"  Previsao Modelo ML (.pkl): R$ {previsao_ml:.2f}\n"
            f"  Tendencia (Modelo ML)    : {tendencia_ml}\n"
            "  ----------------------------------------------------------------------\n"
            f"{linha_rl}\n"
            "  ----------------------------------------------------------------------\n"
            f"  RL: {resumo_rl} | ML: {previsao_ml:.2f} | Tendencia: {tendencia_curta.capitalize()}\n"
            "  ======================================================================"
        )
        return relatorio

    except ValueError as e:
        return f"  [ERRO] Dados numericos invalidos recebidos do C++: {e}"
    except Exception as e:
        return f"  [ERRO] Falha durante a execucao da previsao: {type(e).__name__}: {e}"

