# ============================================================
# Arquivo:   motor_preditivo.py
# Descricao: Modulo externo em Python invocado pelo C++ via
#            Python C API. Recebe os dados do perfil e o
#            historico de gastos, estima variaveis faltantes
#            no modo simplificado, calcula a Regressao Linear
#            Simples (y = a*x + b) e executa o modelo de
#            Machine Learning treinado (.pkl), retornando o
#            comparativo completo ao gerenciador em C++.
#
# Formato da string recebida do C++:
#   "<features separadas por virgula>|<gasto1;gasto2;...;gastoN>"
#   - Modo simplificado: 5 campos
#       renda,gasto,score,categoria,estresse
#   - Modo detalhado: 19 campos
#       renda,gasto,score,categoria,estresse,savings_rate,budget_goal,
#       cenario,endividamento,emprestimo,investimento,assinaturas,
#       reserva,transacoes,tipo_renda,aluguel,fluxo_caixa,
#       advice_score,fraud_flag
#   - Historico: gastos mensais em ordem cronologica (pode ser vazio).
# ============================================================

import os

import joblib
import numpy as np
import pandas as pd

# Diretorio deste modulo: os arquivos .pkl sao procurados aqui, e nao no
# diretorio de onde o executavel foi chamado.
DIRETORIO_BASE = os.path.dirname(os.path.abspath(__file__))


def _caminho(nome_arquivo):
    """Monta o caminho absoluto de um artefato salvo ao lado deste modulo."""
    return os.path.join(DIRETORIO_BASE, nome_arquivo)


# Carrega o modelo e os transformadores serializados uma unica vez na importacao.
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
        "Copie os .pkl reais para esta pasta ou rode 'python gerar_modelo_ficticio.py' para testes."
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
        f"(scikit-learn instalado: {versao_sklearn}; os .pkl foram salvos com o 1.2.2)"
    )

# Colunas usadas no pre-processamento (mesma ordem do treinamento_modelo.py).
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


def calcular_regressao_linear(historico_gastos):
    """
    Calcula a previsao para o proximo periodo (x = n + 1) usando
    Regressao Linear Simples por minimos quadrados: y = a * x + b,
    em que x e o indice do mes (1, 2, ..., n) e y o gasto do mes.
    Retorna (previsao, a, b), ou (None, 0.0, 0.0) se houver menos
    de 2 pontos no historico.
    """
    n = len(historico_gastos)
    if n < 2:
        return None, 0.0, 0.0

    x = np.arange(1, n + 1, dtype=float)
    y = np.array(historico_gastos, dtype=float)

    soma_x = np.sum(x)
    soma_y = np.sum(y)
    soma_xy = np.sum(x * y)
    soma_x2 = np.sum(x * x)

    # Com x = 1..n e n >= 2 o denominador e sempre positivo.
    denominador = n * soma_x2 - soma_x ** 2

    a = (n * soma_xy - soma_x * soma_y) / denominador
    b = (soma_y - a * soma_x) / n
    proximo_x = float(n + 1)
    previsao_rl = max(0.0, float(a * proximo_x + b))

    return previsao_rl, float(a), float(b)


def _estimar_perfil_simplificado(renda, score, categoria, estresse):
    """
    Modo simplificado: estima dinamicamente, a partir da renda, as
    features que o analista nao informou (ex.: endividamento de 30%).
    """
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


def _montar_perfil(partes):
    """
    Converte os campos recebidos do C++ em um DataFrame de uma linha com
    as 18 features do modelo. Retorna (DataFrame, gasto_atual).
    """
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


def _validar_categorias(dados):
    """
    Confere se os valores textuais existem nos encoders treinados.
    Retorna uma mensagem de erro ou None.
    """
    for coluna, categorias in zip(COLS_NOMINAIS, ENCODER.categories_):
        valor = dados.at[0, coluna]
        if valor not in list(categorias):
            return f"valor '{valor}' invalido para '{coluna}'. Aceitos: {', '.join(map(str, categorias))}"

    niveis = list(ORDINAL.categories_[0])
    valor = dados.at[0, COLS_ORDINAIS[0]]
    if valor not in niveis:
        return f"nivel de estresse '{valor}' invalido. Aceitos: {', '.join(niveis)}"
    return None


def _prever_ml(dados):
    """Aplica o pipeline de pre-processamento do treinamento e o modelo .pkl."""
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


def _texto_tendencia(diferenca):
    """Converte a diferenca entre previsao e gasto atual em ALTA/QUEDA/ESTAVEL."""
    if diferenca > 0.005:
        return "ALTA", f"ALTA (+ R$ {diferenca:.2f})"
    if diferenca < -0.005:
        return "QUEDA", f"QUEDA (- R$ {abs(diferenca):.2f})"
    return "ESTAVEL", "ESTAVEL (R$ 0.00)"


def prever(dados_str):
    """
    Funcao principal chamada pelo C++ via Python C API.
    Recebe a string formatada e devolve o relatorio comparativo.
    Qualquer erro e devolvido como texto iniciado por "[ERRO]".
    """
    if MODELO is None:
        return f"  [ERRO] Nao foi possivel carregar o modelo/transformadores. Detalhe: {ERRO_CARREGAMENTO}"

    try:
        # Separa os dados do perfil selecionado da serie historica de gastos.
        str_perfil, _, str_historico = dados_str.partition('|')
        partes = str_perfil.split(',')

        if len(partes) not in (QTD_CAMPOS_SIMPLIFICADO, QTD_CAMPOS_DETALHADO):
            return (f"  [ERRO] Quantidade de campos invalida: {len(partes)} "
                    f"(esperado {QTD_CAMPOS_SIMPLIFICADO} ou {QTD_CAMPOS_DETALHADO}).")

        dados, gasto_atual = _montar_perfil(partes)

        erro = _validar_categorias(dados)
        if erro is not None:
            return f"  [ERRO] {erro}"

        # =========================================================
        # 1) PREVISAO VIA MACHINE LEARNING (.pkl)
        # =========================================================
        previsao_ml = _prever_ml(dados)
        tendencia_curta, tendencia_ml = _texto_tendencia(previsao_ml - gasto_atual)

        # =========================================================
        # 2) PREVISAO VIA REGRESSAO LINEAR SIMPLES (historico)
        # =========================================================
        historico = [float(v) for v in str_historico.split(';') if v.strip() != ""]
        previsao_rl, coef_a, coef_b = calcular_regressao_linear(historico)

        if previsao_rl is not None:
            _, tendencia_rl = _texto_tendencia(previsao_rl - historico[-1])
            linha_rl = (
                f"  Regressao Linear Simples : R$ {previsao_rl:.2f} "
                f"(reta y = {coef_a:.2f}x + {coef_b:.2f}, n={len(historico)})\n"
                f"  Tendencia (Reg. Linear)  : {tendencia_rl}\n"
                f"  Diferenca (ML - Reg.Lin) : R$ {previsao_ml - previsao_rl:+.2f}"
            )
            resumo_rl = f"{previsao_rl:.2f}"
        else:
            linha_rl = (
                "  Regressao Linear Simples : Indisponivel "
                "(cadastre ao menos 2 perfis para tracar a reta de tendencia)"
            )
            resumo_rl = "N/D"

        # =========================================================
        # FORMATACAO DO RELATORIO COMPARATIVO
        # =========================================================
        modo = "Simplificado (features estimadas)" if len(partes) == QTD_CAMPOS_SIMPLIFICADO else "Detalhado"
        relatorio = (
            "  ======================================================================\n"
            "  COMPARATIVO PREDITIVO DE GASTOS (PYTHON + MACHINE LEARNING)\n"
            "  ======================================================================\n"
            f"  Modo do Perfil           : {modo}\n"
            f"  Gasto Historico Base     : R$ {gasto_atual:.2f}\n"
            f"  Previsao Modelo ML (.pkl): R$ {previsao_ml:.2f}\n"
            f"  Tendencia (Modelo ML)    : {tendencia_ml}\n"
            "  ----------------------------------------------------------------------\n"
            f"{linha_rl}\n"
            "  ----------------------------------------------------------------------\n"
            f"  Resumo -> RL: {resumo_rl} | ML: {previsao_ml:.2f} | Tendencia: {tendencia_curta.capitalize()}\n"
            "  ======================================================================"
        )
        return relatorio

    except ValueError as e:
        return f"  [ERRO] Dados numericos invalidos recebidos do C++: {e}"
    except Exception as e:
        return f"  [ERRO] Falha durante a execucao da previsao: {type(e).__name__}: {e}"


# Nome antigo mantido por compatibilidade.
processar_e_prever = prever
