-- ============================================================
-- Arquivo: schema.sql
-- Descricao: Tabela "perfis" do banco SQLite. O programa cria
--            a mesma tabela ao abrir financas.db. Para criar
--            manualmente: sqlite3 financas.db < schema.sql
--
-- Simplificado (tipo 'S'): preenche mes_ano, renda, gasto_total,
-- score, categoria e nivel_estresse. O resto fica com o padrao.
-- Detalhado (tipo 'D'): preenche todas as colunas.
-- ============================================================

CREATE TABLE IF NOT EXISTS perfis (
    id                   INTEGER PRIMARY KEY AUTOINCREMENT,
    mes_ano              TEXT NOT NULL,   -- MM/AAAA
    tipo                 TEXT NOT NULL,   -- 'S' = simplificado | 'D' = detalhado

    -- Bloco 1: Perfil do Cliente
    renda                REAL,            -- Renda mensal (R$)
    score                REAL,            -- Score de credito (0 a 1000)
    tipo_renda           TEXT,            -- Salary | Freelance | Mixed
    nivel_estresse       TEXT,            -- Low | Medium | High
    categoria            TEXT,            -- Categoria principal de gasto (ex.: Rent)

    -- Bloco 2: Dividas e Custos Fixos
    gasto_total          REAL,            -- Gasto total do mes (R$)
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
