-- ============================================================
-- Arquivo: schema.sql
-- Descricao: Estrutura da tabela "perfis" do Sistema de Analise
--            Financeira Empresarial (SQLite).
--
-- A mesma instrucao e executada automaticamente pelo construtor
-- da classe GerenciadorFinanceiro ao abrir "financas.db". Este
-- arquivo documenta a tabela e permite criar o banco manualmente:
--     sqlite3 financas.db < schema.sql
--
-- Modo simplificado (tipo = 'S'): o analista informa mes_ano,
-- renda, gasto_total, score, categoria e nivel_estresse. As
-- demais colunas ficam com valores padrao e as features que
-- faltam sao estimadas pelo Python (motor_preditivo.py).
-- Modo detalhado (tipo = 'D'): todas as colunas sao informadas.
-- ============================================================

CREATE TABLE IF NOT EXISTS perfis (
    id                   INTEGER PRIMARY KEY AUTOINCREMENT,
    mes_ano              TEXT NOT NULL,   -- MM/AAAA (ordena o historico da regressao)
    tipo                 TEXT NOT NULL,   -- 'S' = simplificado | 'D' = detalhado

    -- Bloco 1: Perfil do Cliente
    renda                REAL,            -- Renda mensal (R$)
    score                REAL,            -- Score de credito (0 a 1000)
    tipo_renda           TEXT,            -- Salary | Freelance | Mixed
    nivel_estresse       TEXT,            -- Low | Medium | High
    categoria            TEXT,            -- Categoria principal de gasto (ex.: Rent)

    -- Bloco 2: Dividas e Custos Fixos
    gasto_total          REAL,            -- Gasto total do mes (historico da RL)
    taxa_endividamento   REAL,            -- Divida / renda (0 a 1)
    pagamento_emprestimo REAL,            -- Parcela mensal de emprestimos (R$)
    aluguel              REAL,            -- Aluguel ou financiamento (R$)

    -- Bloco 3: Comportamento Financeiro
    valor_investido      REAL,            -- Valor investido no mes (R$)
    fundo_emergencia     REAL,            -- Reserva de emergencia (R$)
    qtd_assinaturas      INTEGER,         -- Assinaturas ativas
    qtd_transacoes       INTEGER,         -- Transacoes no mes
    taxa_poupanca        REAL,            -- Fracao da renda poupada (0 a 1)
    meta_orcamento       REAL,            -- Meta de orcamento mensal (R$)
    cenario_economico    TEXT,            -- normal | inflation | recession
    fluxo_caixa          TEXT,            -- Positive | Negative | Neutral
    nota_aconselhamento  REAL,            -- 0 a 100
    flag_fraude          INTEGER          -- 0 = nao | 1 = sim
);
