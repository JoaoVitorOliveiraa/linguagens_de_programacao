# ============================================================
# Arquivo:   motor_preditivo.py
# Descricao: Modulo externo em Python invocado pelo C++ via
#            Python C API. Recebe os dados do perfil e o
#            historico de gastos, estima variaveis faltantes
#            no modo simplificado, calcula a Regressao Linear
#            Simples (y = a*x + b) e executa o modelo de
#            Machine Learning treinado (.pkl), retornando o
#            comparativo completo ao gerenciador em C++.
# ============================================================

import joblib
import numpy as np
import pandas as pd

# Carrega o modelo e os transformadores serializados uma unica vez na importacao.
try:
    MODELO = joblib.load('melhor_modelo_otimizado.pkl')
    ENCODER = joblib.load('encoder.pkl')
    ORDINAL = joblib.load('ordinal_encoder.pkl')
    POWER = joblib.load('power.pkl')
    SCALER = joblib.load('scaler.pkl')
    PCA = joblib.load('pca.pkl')
    ERRO_CARREGAMENTO = None
except Exception as e:
    MODELO = None
    ERRO_CARREGAMENTO = str(e)


def calcular_regressao_linear(historico_gastos):
    """
    Calcula a previsao para o proximo periodo (x = n + 1) usando
    Regressao Linear Simples: y = a * x + b.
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

    denominador = n * soma_x2 - soma_x ** 2
    
    if denominador == 0:
        return float(y[-1]), 0.0, float(y[-1])

    a = (n * soma_xy - soma_x * soma_y) / denominador
    b = (soma_y - a * soma_x) / n
    proximo_x = float(n + 1)
    previsao_rl = max(0.0, float(a * proximo_x + b))

    return previsao_rl, float(a), float(b)


def processar_e_prever(dados_string):
    """
    Funcao principal chamada pelo C++.
    """
    if MODELO is None:
        return f"  [ERRO] Modelo nao encontrado. Detalhe: {ERRO_CARREGAMENTO}"

    try:
        # Separa os dados do perfil selecionado da serie historica de gastos.
        if '|' in dados_string:
            str_perfil, str_historico = dados_string.split('|', 1)
        else:
            str_perfil, str_historico = dados_string, ""

        partes = str_perfil.split(',')

        # =========================================================
        # CASO 1: MODO SIMPLIFICADO (5 dados enviados pelo C++)
        # =========================================================
        if len(partes) == 5:
            renda = float(partes[0])
            gasto_atual = float(partes[1])
            score = float(partes[2])
            categoria = partes[3]
            estresse = partes[4]

            # Estima dinamicamente as variaveis faltantes com base na renda
            dados = pd.DataFrame([{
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
                'financial_stress_level': estresse
            }])

        # =========================================================
        # CASO 2: MODO DETALHADO (19 dados enviados pelo C++)
        # =========================================================
        else:
            renda = float(partes[0])
            gasto_atual = float(partes[1])
            score = float(partes[2])
            categoria = partes[3]
            estresse = partes[4]
            savings = float(partes[5])
            budget = float(partes[6])
            scenario = partes[7]
            dirt = float(partes[8])
            loan = float(partes[9])
            invest = float(partes[10])
            subs = int(partes[11])
            fund = float(partes[12])
            trans = int(partes[13])
            inc_type = partes[14]
            rent = float(partes[15])
            flow = partes[16]
            advice = float(partes[17])
            fraud = int(partes[18])

            dados = pd.DataFrame([{
                'monthly_income': renda,
                'credit_score': score,
                'savings_rate': savings,
                'budget_goal': budget,
                'financial_scenario': scenario,
                'debt_to_income_ratio': dirt,
                'loan_payment': loan,
                'investment_amount': invest,
                'subscription_services': subs,
                'emergency_fund': fund,
                'transaction_count': trans,
                'fraud_flag': fraud,
                'income_type': inc_type,
                'rent_or_mortgage': rent,
                'category': categoria,
                'cash_flow_status': flow,
                'financial_advice_score': advice,
                'financial_stress_level': estresse
            }])

        # =========================================================
        # PIPELINE DE PRE-PROCESSAMENTO (identico ao treinamento)
        # =========================================================
        cols_nominais = ['financial_scenario', 'income_type', 'category', 'cash_flow_status']
        enc_nom = ENCODER.transform(dados[cols_nominais])
        df_nom = pd.DataFrame(enc_nom, columns=ENCODER.get_feature_names_out(cols_nominais))

        cols_ordinais = ['financial_stress_level']
        enc_ord = ORDINAL.transform(dados[cols_ordinais]).astype(float)
        df_ord = pd.DataFrame(enc_ord, columns=cols_ordinais)

        cols_cauda_longa = ['investment_amount', 'emergency_fund', 'rent_or_mortgage']
        enc_power = POWER.transform(dados[cols_cauda_longa])
        df_power = pd.DataFrame(enc_power, columns=cols_cauda_longa)

        cols_normais = [
            'monthly_income', 'credit_score', 'debt_to_income_ratio', 'loan_payment',
            'subscription_services', 'transaction_count', 'financial_advice_score',
            'savings_rate', 'budget_goal', 'fraud_flag'
        ]

        df_para_escalar = pd.concat([dados[cols_normais], df_ord, df_nom], axis=1)
        enc_scaled = SCALER.transform(df_para_escalar)

        df_final = np.hstack((enc_scaled, df_power.values))
        final_pca = PCA.transform(df_final)

        # =========================================================
        # 1) PREVISAO VIA MACHINE LEARNING (.pkl)
        # =========================================================
        previsao_ml = float(max(0.0, MODELO.predict(final_pca)[0]))
        diferenca_ml = previsao_ml - gasto_atual

        if diferenca_ml > 0:
            tendencia_ml = f"ALTA (+ R$ {diferenca_ml:.2f})"
        elif diferenca_ml < 0:
            tendencia_ml = f"QUEDA (- R$ {abs(diferenca_ml):.2f})"
        else:
            tendencia_ml = "ESTAVEL (R$ 0.00)"

        # =========================================================
        # 2) PREVISAO VIA REGRESSAO LINEAR SIMPLES (Historico)
        # =========================================================
        historico = [float(v) for v in str_historico.split(';') if v.strip() != ""]
        previsao_rl, coef_a, coef_b = calcular_regressao_linear(historico)

        if previsao_rl is not None:
            dif_modelos = previsao_ml - previsao_rl
            linha_rl = (
                f"  Regressao Linear Simples : R$ {previsao_rl:.2f} "
                f"(reta y = {coef_a:.2f}x + {coef_b:.2f}, n={len(historico)})\n"
                f"  Diferenca (ML - Reg.Lin) : R$ {dif_modelos:+.2f}"
            )
        else:
            linha_rl = (
                "  Regressao Linear Simples : Indisponivel "
                "(cadastre ao menos 2 perfis para tragar a reta de tendencia)"
            )

        # =========================================================
        # FORMATACAO DO RELATORIO COMPARATIVO
        # =========================================================
        relatorio = (
            "  ======================================================================\n"
            "  COMPARATIVO PREDITIVO DE GASTOS (PYTHON + MACHINE LEARNING)\n"
            "  ======================================================================\n"
            f"  Gasto Historico Base     : R$ {gasto_atual:.2f}\n"
            f"  Previsao Modelo ML (.pkl): R$ {previsao_ml:.2f}\n"
            f"  Tendencia (Modelo ML)    : {tendencia_ml}\n"
            "  ----------------------------------------------------------------------\n"
            f"{linha_rl}\n"
            "  ======================================================================"
        )
        return relatorio

    except Exception as e:
        return f"  [ERRO] Falha durante a execucao da previsao: {str(e)}"