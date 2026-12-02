-- ============================================================
-- Arquivo: schema.sql
-- Descricao: Estrutura da tabela "perfis" do Sistema de Analise
--            Financeira Empresarial (SQLite).
--
-- A mesma instrucao e executada automaticamente pelo construtor
-- de GerenciadorFinanceiro ao abrir "financas.db". Este arquivo
-- serve como documentacao e para criar o banco manualmente:
--     sqlite3 financas.db < schema.sql
--
-- Modo simplificado (tipo = 'S'): preenche mes_ano, renda,
-- gastoTotal, score, categoriaPrincipal e nivelEstresse; as demais
-- colunas recebem os valores padrao e sao estimadas pelo Python.
-- Modo detalhado (tipo = 'D'): preenche todas as colunas.
-- ============================================================

CREATE TABLE IF NOT EXISTS perfis (
    id                     INTEGER PRIMARY KEY AUTOINCREMENT,
    mes_ano                TEXT,      -- MM/AAAA (ordena o historico da regressao)
    tipo                   TEXT,      -- 'S' = simplificado, 'D' = detalhado

    -- Bloco 1: Perfil do Cliente
    renda                  REAL,      -- monthly_income
    score                  REAL,      -- credit_score (0 a 1000)
    income_type            TEXT,      -- Salary / Freelance / Mixed
    nivelEstresse          TEXT,      -- financial_stress_level: Low / Medium / High
    categoriaPrincipal     TEXT,      -- category (ex.: Rent, Groceries, ...)

    -- Bloco 2: Dividas e Custos Fixos
    gastoTotal             REAL,      -- gasto total do mes (historico para a RL)
    debt_to_income_ratio   REAL,      -- taxa de endividamento (0 a 1)
    loan_payment           REAL,
    rent_or_mortgage       REAL,

    -- Bloco 3: Comportamento Financeiro
    investment_amount      REAL,
    emergency_fund         REAL,
    subscription_services  INTEGER,
    transaction_count      INTEGER,
    savings_rate           REAL,      -- taxa de poupanca (0 a 1)
    budget_goal            REAL,
    financial_scenario     TEXT,      -- normal / inflation / recession
    cash_flow_status       TEXT,      -- Positive / Negative / Neutral
    financial_advice_score REAL,      -- 0 a 100
    fraud_flag             INTEGER    -- 0 ou 1
);
