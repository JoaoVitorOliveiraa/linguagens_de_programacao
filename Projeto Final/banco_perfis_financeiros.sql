-- ============================================================
-- Arquivo: banco_perfis_financeiros.sql
-- Descricao: Tabela "perfis" do banco SQLite. O programa cria
--            a mesma tabela ao abrir financas.db. Para criar
--            manualmente: sqlite3 financas.db < banco_perfis_financeiros.sql
--
-- Simplificado (tipo 'S'): preenche mes_ano, renda, score,
-- nivel_estresse, categoria e gasto_total. As outras colunas
-- ficam NULL (o Python estima esses valores na previsao).
-- Detalhado (tipo 'D'): preenche todas as colunas.
-- Os CHECK valem para dados novos; NULL passa em todos eles.
-- ============================================================

CREATE TABLE IF NOT EXISTS perfis (
    id                   INTEGER PRIMARY KEY AUTOINCREMENT,
    mes_ano              TEXT NOT NULL CHECK (mes_ano LIKE '__/____'),  -- MM/AAAA
    tipo                 TEXT NOT NULL CHECK (tipo IN ('S', 'D')),      -- S = simplificado | D = detalhado

    -- Bloco 1: Perfil do Cliente
    renda                REAL NOT NULL CHECK (renda >= 0),              -- Renda mensal (R$)
    score                REAL NOT NULL CHECK (score BETWEEN 0 AND 1000),
    tipo_renda           TEXT,                                          -- Salary | Freelance | Mixed
    nivel_estresse       TEXT NOT NULL,                                 -- Low | Medium | High
    categoria            TEXT NOT NULL,                                 -- Categoria principal (ex.: Rent)

    -- Bloco 2: Dividas e Custos Fixos
    gasto_total          REAL NOT NULL CHECK (gasto_total >= 0),        -- Gasto total do mes (R$)
    taxa_endividamento   REAL CHECK (taxa_endividamento BETWEEN 0 AND 1),
    pagamento_emprestimo REAL CHECK (pagamento_emprestimo >= 0),        -- Parcela de emprestimos (R$)
    aluguel              REAL CHECK (aluguel >= 0),                     -- Aluguel ou financiamento (R$)

    -- Bloco 3: Comportamento Financeiro
    valor_investido      REAL CHECK (valor_investido >= 0),             -- Valor investido no mes (R$)
    fundo_emergencia     REAL CHECK (fundo_emergencia >= 0),            -- Reserva de emergencia (R$)
    qtd_assinaturas      INTEGER CHECK (qtd_assinaturas >= 0),
    qtd_transacoes       INTEGER CHECK (qtd_transacoes >= 0),
    taxa_poupanca        REAL CHECK (taxa_poupanca BETWEEN 0 AND 1),    -- Fracao da renda poupada
    meta_orcamento       REAL CHECK (meta_orcamento >= 0),              -- Meta de orcamento (R$)
    cenario_economico    TEXT,                                          -- normal | inflation | recession
    fluxo_caixa          TEXT,                                          -- Positive | Negative | Neutral
    nota_aconselhamento  REAL CHECK (nota_aconselhamento BETWEEN 0 AND 100),
    flag_fraude          INTEGER CHECK (flag_fraude IN (0, 1))          -- 0 = nao | 1 = sim
);
