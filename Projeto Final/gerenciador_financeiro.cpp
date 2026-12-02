// ============================================================
// Arquivo: gerenciador_financeiro.cpp
// Descricao: Implementacao da classe GerenciadorFinanceiro.
//            As consultas usam sqlite3_prepare_v2 e bind.
// ============================================================

#include <cstdlib>
#include "gerenciador_financeiro.h"

// Colunas na ordem lida por lePerfil.
static const string COLUNAS_PERFIL =
    "id, mes_ano, tipo, renda, score, tipo_renda, nivel_estresse, categoria, "
    "gasto_total, taxa_endividamento, pagamento_emprestimo, aluguel, "
    "valor_investido, fundo_emergencia, qtd_assinaturas, qtd_transacoes, "
    "taxa_poupanca, meta_orcamento, cenario_economico, fluxo_caixa, "
    "nota_aconselhamento, flag_fraude";

// ------------------------------------------------------------
// Funcao auxiliar textoColuna: le uma coluna de texto
// (retorna "" se for NULL).
// ------------------------------------------------------------
static string textoColuna(sqlite3_stmt *stmt, int coluna) {
    const unsigned char *texto = sqlite3_column_text(stmt, coluna);
    return (texto != NULL) ? string((const char *) texto) : string("");
}

// ------------------------------------------------------------
// Construtor: abre o banco e cria a tabela. Se falhar,
// encerra o programa.
// ------------------------------------------------------------
GerenciadorFinanceiro::GerenciadorFinanceiro(string nome) : db(NULL), nomeBanco(nome) {
    if (sqlite3_open(nomeBanco.c_str(), &db) != SQLITE_OK) {
        cerr << "[ERRO] Nao foi possivel abrir o banco " << nomeBanco << ": "
             << sqlite3_errmsg(db) << endl;
        sqlite3_close(db);
        exit(1);
    }

    if (!criaTabela()) {
        cerr << "[ERRO] Nao foi possivel criar a tabela perfis: " << sqlite3_errmsg(db) << endl;
        sqlite3_close(db);
        exit(1);
    }

    // Bancos antigos podem ter buracos nos IDs: arruma ao abrir.
    renumeraIds();
}

// ------------------------------------------------------------
// Destrutor: fecha o banco.
// ------------------------------------------------------------
GerenciadorFinanceiro::~GerenciadorFinanceiro() {
    sqlite3_close(db);
}

// ------------------------------------------------------------
// criaTabela: mesma tabela do schema.sql.
// ------------------------------------------------------------
bool GerenciadorFinanceiro::criaTabela() {
    string sql = "CREATE TABLE IF NOT EXISTS perfis ("
                 "id INTEGER PRIMARY KEY AUTOINCREMENT, "
                 "mes_ano TEXT NOT NULL, tipo TEXT NOT NULL, "
                 "renda REAL, score REAL, tipo_renda TEXT, nivel_estresse TEXT, categoria TEXT, "
                 "gasto_total REAL, taxa_endividamento REAL, pagamento_emprestimo REAL, aluguel REAL, "
                 "valor_investido REAL, fundo_emergencia REAL, qtd_assinaturas INTEGER, "
                 "qtd_transacoes INTEGER, taxa_poupanca REAL, meta_orcamento REAL, "
                 "cenario_economico TEXT, fluxo_caixa TEXT, nota_aconselhamento REAL, "
                 "flag_fraude INTEGER);";
    return sqlite3_exec(db, sql.c_str(), NULL, NULL, NULL) == SQLITE_OK;
}

// ------------------------------------------------------------
// inserePerfil: insere o perfil no banco.
// ------------------------------------------------------------
bool GerenciadorFinanceiro::inserePerfil(const PerfilFinanceiro &p) {
    string sql = "INSERT INTO perfis (mes_ano, tipo, renda, score, tipo_renda, nivel_estresse, "
                 "categoria, gasto_total, taxa_endividamento, pagamento_emprestimo, aluguel, "
                 "valor_investido, fundo_emergencia, qtd_assinaturas, qtd_transacoes, "
                 "taxa_poupanca, meta_orcamento, cenario_economico, fluxo_caixa, "
                 "nota_aconselhamento, flag_fraude) "
                 "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?);";
    sqlite3_stmt *stmt = NULL;

    if (sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, NULL) != SQLITE_OK) {
        cerr << "[ERRO] " << sqlite3_errmsg(db) << endl;
        return false;
    }

    string tipo(1, p.getTipo());
    sqlite3_bind_text(stmt, 1, p.getMesAno().c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, tipo.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_double(stmt, 3, p.getRenda());
    sqlite3_bind_double(stmt, 4, p.getScore());
    sqlite3_bind_text(stmt, 5, p.getTipoRenda().c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 6, p.getNivelEstresse().c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 7, p.getCategoria().c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_double(stmt, 8, p.getGastoTotal());
    sqlite3_bind_double(stmt, 9, p.getTaxaEndividamento());
    sqlite3_bind_double(stmt, 10, p.getPagamentoEmprestimo());
    sqlite3_bind_double(stmt, 11, p.getAluguel());
    sqlite3_bind_double(stmt, 12, p.getValorInvestido());
    sqlite3_bind_double(stmt, 13, p.getFundoEmergencia());
    sqlite3_bind_int(stmt, 14, p.getQtdAssinaturas());
    sqlite3_bind_int(stmt, 15, p.getQtdTransacoes());
    sqlite3_bind_double(stmt, 16, p.getTaxaPoupanca());
    sqlite3_bind_double(stmt, 17, p.getMetaOrcamento());
    sqlite3_bind_text(stmt, 18, p.getCenarioEconomico().c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 19, p.getFluxoCaixa().c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_double(stmt, 20, p.getNotaAconselhamento());
    sqlite3_bind_int(stmt, 21, p.getFlagFraude());

    bool sucesso = (sqlite3_step(stmt) == SQLITE_DONE);
    if (!sucesso) {
        cerr << "[ERRO] " << sqlite3_errmsg(db) << endl;
    }
    sqlite3_finalize(stmt);
    return sucesso;
}

// ------------------------------------------------------------
// lePerfil: cria um perfil com os dados da linha atual.
// ------------------------------------------------------------
PerfilFinanceiro GerenciadorFinanceiro::lePerfil(sqlite3_stmt *stmt) {
    PerfilFinanceiro p;
    string tipo = textoColuna(stmt, 2);

    p.setId(sqlite3_column_int(stmt, 0));
    p.setMesAno(textoColuna(stmt, 1));
    p.setTipo(tipo.empty() ? 'S' : tipo[0]);
    p.setRenda(sqlite3_column_double(stmt, 3));
    p.setScore(sqlite3_column_double(stmt, 4));
    p.setTipoRenda(textoColuna(stmt, 5));
    p.setNivelEstresse(textoColuna(stmt, 6));
    p.setCategoria(textoColuna(stmt, 7));
    p.setGastoTotal(sqlite3_column_double(stmt, 8));
    p.setTaxaEndividamento(sqlite3_column_double(stmt, 9));
    p.setPagamentoEmprestimo(sqlite3_column_double(stmt, 10));
    p.setAluguel(sqlite3_column_double(stmt, 11));
    p.setValorInvestido(sqlite3_column_double(stmt, 12));
    p.setFundoEmergencia(sqlite3_column_double(stmt, 13));
    p.setQtdAssinaturas(sqlite3_column_int(stmt, 14));
    p.setQtdTransacoes(sqlite3_column_int(stmt, 15));
    p.setTaxaPoupanca(sqlite3_column_double(stmt, 16));
    p.setMetaOrcamento(sqlite3_column_double(stmt, 17));
    p.setCenarioEconomico(textoColuna(stmt, 18));
    p.setFluxoCaixa(textoColuna(stmt, 19));
    p.setNotaAconselhamento(sqlite3_column_double(stmt, 20));
    p.setFlagFraude(sqlite3_column_int(stmt, 21));
    return p;
}

// ------------------------------------------------------------
// buscaPerfis: retorna todos os perfis por ordem de ID.
// ------------------------------------------------------------
vector <PerfilFinanceiro> GerenciadorFinanceiro::buscaPerfis() {
    vector <PerfilFinanceiro> perfis;
    string sql = "SELECT " + COLUNAS_PERFIL + " FROM perfis ORDER BY id;";
    sqlite3_stmt *stmt = NULL;

    if (sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, NULL) == SQLITE_OK) {
        while (sqlite3_step(stmt) == SQLITE_ROW) {
            perfis.push_back(lePerfil(stmt));
        }
    } else {
        cerr << "[ERRO] " << sqlite3_errmsg(db) << endl;
    }
    sqlite3_finalize(stmt);
    return perfis;
}

// ------------------------------------------------------------
// buscaPerfil: procura o perfil pelo ID.
// ------------------------------------------------------------
bool GerenciadorFinanceiro::buscaPerfil(int id, PerfilFinanceiro &perfil) {
    string sql = "SELECT " + COLUNAS_PERFIL + " FROM perfis WHERE id = ?;";
    sqlite3_stmt *stmt = NULL;
    bool achou = false;

    if (sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, NULL) == SQLITE_OK) {
        sqlite3_bind_int(stmt, 1, id);
        if (sqlite3_step(stmt) == SQLITE_ROW) {
            perfil = lePerfil(stmt);
            achou = true;
        }
    }
    sqlite3_finalize(stmt);
    return achou;
}

// ------------------------------------------------------------
// excluiPerfil: remove o perfil pelo ID. Retorna false se
// nenhuma linha foi apagada.
// ------------------------------------------------------------
bool GerenciadorFinanceiro::excluiPerfil(int id) {
    string sql = "DELETE FROM perfis WHERE id = ?;";
    sqlite3_stmt *stmt = NULL;
    bool removido = false;

    if (sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, NULL) == SQLITE_OK) {
        sqlite3_bind_int(stmt, 1, id);
        removido = (sqlite3_step(stmt) == SQLITE_DONE) && (sqlite3_changes(db) > 0);
    }
    sqlite3_finalize(stmt);

    // Os perfis seguintes descem uma posicao, preenchendo o ID apagado.
    if (removido) {
        renumeraIds();
    }
    return removido;
}

// ------------------------------------------------------------
// renumeraIds: deixa os IDs continuos (1, 2, ..., N), mantendo
// a ordem atual, e acerta o contador do AUTOINCREMENT para que
// o proximo cadastro receba N + 1. Tudo numa transacao: se algo
// falhar, nada muda.
// ------------------------------------------------------------
bool GerenciadorFinanceiro::renumeraIds() {
    // IDs atuais em ordem crescente.
    vector <int> ids;
    sqlite3_stmt *stmt = NULL;
    if (sqlite3_prepare_v2(db, "SELECT id FROM perfis ORDER BY id;", -1, &stmt, NULL) == SQLITE_OK) {
        while (sqlite3_step(stmt) == SQLITE_ROW) {
            ids.push_back(sqlite3_column_int(stmt, 0));
        }
    }
    sqlite3_finalize(stmt);

    // Ja estao continuos: nada a fazer.
    bool continuo = true;
    for (unsigned i = 0; i < ids.size(); i++) {
        if (ids[i] != (int) i + 1) continuo = false;
    }

    if (sqlite3_exec(db, "BEGIN;", NULL, NULL, NULL) != SQLITE_OK) {
        return false;
    }
    bool ok = true;

    if (!continuo) {
        // 1o passo: cada ID vira o novo numero, negativo (evita
        // colisao com IDs que ainda nao foram trocados).
        stmt = NULL;
        ok = sqlite3_prepare_v2(db, "UPDATE perfis SET id = ? WHERE id = ?;", -1, &stmt, NULL) == SQLITE_OK;
        for (unsigned i = 0; ok && i < ids.size(); i++) {
            sqlite3_bind_int(stmt, 1, -((int) i + 1));
            sqlite3_bind_int(stmt, 2, ids[i]);
            ok = (sqlite3_step(stmt) == SQLITE_DONE);
            sqlite3_reset(stmt);
        }
        sqlite3_finalize(stmt);

        // 2o passo: volta para positivo.
        if (ok) {
            ok = sqlite3_exec(db, "UPDATE perfis SET id = -id WHERE id < 0;", NULL, NULL, NULL) == SQLITE_OK;
        }
    }

    // Contador do AUTOINCREMENT = maior ID atual.
    if (ok) {
        ok = sqlite3_exec(db, "UPDATE sqlite_sequence SET seq = (SELECT COALESCE(MAX(id), 0) FROM perfis) "
                              "WHERE name = 'perfis';", NULL, NULL, NULL) == SQLITE_OK;
    }

    sqlite3_exec(db, ok ? "COMMIT;" : "ROLLBACK;", NULL, NULL, NULL);
    return ok;
}

// ------------------------------------------------------------
// montaHistoricoGastos: gastos de todos os perfis ordenados
// por ano e mes, separados por ';' (usado na regressao).
// ------------------------------------------------------------
string GerenciadorFinanceiro::montaHistoricoGastos() {
    string historico = "";
    string sql = "SELECT gasto_total FROM perfis "
                 "ORDER BY CAST(substr(mes_ano, 4, 4) AS INTEGER), "
                 "CAST(substr(mes_ano, 1, 2) AS INTEGER), id;";
    sqlite3_stmt *stmt = NULL;

    if (sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, NULL) == SQLITE_OK) {
        while (sqlite3_step(stmt) == SQLITE_ROW) {
            if (!historico.empty()) historico += ";";
            historico += to_string(sqlite3_column_double(stmt, 0));
        }
    }
    sqlite3_finalize(stmt);
    return historico;
}

// ------------------------------------------------------------
// buscaDadosPrevisao: monta a string enviada ao Python.
// ------------------------------------------------------------
bool GerenciadorFinanceiro::buscaDadosPrevisao(int id, string &dados) {
    PerfilFinanceiro perfil;
    if (!buscaPerfil(id, perfil)) {
        return false;
    }
    dados = perfil.getDadosFormatados() + "|" + montaHistoricoGastos();
    return true;
}
