// ============================================================
// Arquivo: gerenciador_financeiro.cpp
// Descricao: Implementacao da classe GerenciadorFinanceiro.
// ============================================================

#include <cstdlib>
#include "gerenciador_financeiro.h"

// Colunas na ordem lida por lePerfil.
static const string COLUNAS_PERFIL =
    "id, mes_ano, tipo, renda, score, tipo_renda, nivel_estresse, categoria, "
    "gasto_total, taxa_endividamento, pagamento_emprestimo, aluguel, "
    "valor_investido, fundo_emergencia, qtd_assinaturas, qtd_transacoes, "
    "taxa_poupanca, meta_orcamento, cenario_economico, fluxo_caixa, "
    "nota_aconselhamento, flag_fraude, cliente";

// ------------------------------------------------------------
// Funcao auxiliar textoColuna: le uma coluna de texto
// (retorna "" se for NULL).
// ------------------------------------------------------------
static string textoColuna(sqlite3_stmt *stmt, int coluna) {
    const unsigned char *texto = sqlite3_column_text(stmt, coluna);
    return (texto != NULL) ? string((const char *) texto) : string("");
}

// ------------------------------------------------------------
// Construtor: abre o banco e cria a tabela (encerra se falhar).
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
    arrumaIds();
}

// ------------------------------------------------------------
// Destrutor: fecha o banco.
// ------------------------------------------------------------
GerenciadorFinanceiro::~GerenciadorFinanceiro() {
    sqlite3_close(db);
}

// ------------------------------------------------------------
// criaTabela: mesma tabela do banco_perfis_financeiros.sql.
// ------------------------------------------------------------
bool GerenciadorFinanceiro::criaTabela() {
    string sql = "CREATE TABLE IF NOT EXISTS perfis ("
                 "id INTEGER PRIMARY KEY AUTOINCREMENT, "
                 "mes_ano TEXT NOT NULL CHECK (mes_ano LIKE '__/____'), "
                 "tipo TEXT NOT NULL CHECK (tipo IN ('S', 'D')), "
                 "renda REAL NOT NULL CHECK (renda >= 0), "
                 "score REAL NOT NULL CHECK (score BETWEEN 0 AND 1000), "
                 "tipo_renda TEXT, "
                 "nivel_estresse TEXT NOT NULL, "
                 "categoria TEXT NOT NULL, "
                 "gasto_total REAL NOT NULL CHECK (gasto_total >= 0), "
                 "taxa_endividamento REAL CHECK (taxa_endividamento BETWEEN 0 AND 1), "
                 "pagamento_emprestimo REAL CHECK (pagamento_emprestimo >= 0), "
                 "aluguel REAL CHECK (aluguel >= 0), "
                 "valor_investido REAL CHECK (valor_investido >= 0), "
                 "fundo_emergencia REAL CHECK (fundo_emergencia >= 0), "
                 "qtd_assinaturas INTEGER CHECK (qtd_assinaturas >= 0), "
                 "qtd_transacoes INTEGER CHECK (qtd_transacoes >= 0), "
                 "taxa_poupanca REAL CHECK (taxa_poupanca BETWEEN 0 AND 1), "
                 "meta_orcamento REAL CHECK (meta_orcamento >= 0), "
                 "cenario_economico TEXT, "
                 "fluxo_caixa TEXT, "
                 "nota_aconselhamento REAL CHECK (nota_aconselhamento BETWEEN 0 AND 100), "
                 "flag_fraude INTEGER CHECK (flag_fraude IN (0, 1)), "
                 "cliente TEXT NOT NULL);";
    if (sqlite3_exec(db, sql.c_str(), NULL, NULL, NULL) != SQLITE_OK) {
        return false;
    }

    // Banco de versao antiga (sem a coluna cliente): adiciona a coluna
    // e os registros antigos ficam todos no mesmo cliente.
    sqlite3_stmt *stmt = NULL;
    bool temCliente = false;
    if (sqlite3_prepare_v2(db, "PRAGMA table_info(perfis);", -1, &stmt, NULL) == SQLITE_OK) {
        while (sqlite3_step(stmt) == SQLITE_ROW) {
            if (textoColuna(stmt, 1) == "cliente") temCliente = true;
        }
    }
    sqlite3_finalize(stmt);

    if (!temCliente) {
        return sqlite3_exec(db, "ALTER TABLE perfis ADD COLUMN cliente TEXT NOT NULL DEFAULT 'Cliente 1';",
                            NULL, NULL, NULL) == SQLITE_OK;
    }
    return true;
}

// ------------------------------------------------------------
// inserePerfil: insere o perfil no banco.
// ------------------------------------------------------------
bool GerenciadorFinanceiro::inserePerfil(const PerfilFinanceiro &p) {
    string sql = "INSERT INTO perfis (mes_ano, tipo, renda, score, tipo_renda, nivel_estresse, "
                 "categoria, gasto_total, taxa_endividamento, pagamento_emprestimo, aluguel, "
                 "valor_investido, fundo_emergencia, qtd_assinaturas, qtd_transacoes, "
                 "taxa_poupanca, meta_orcamento, cenario_economico, fluxo_caixa, "
                 "nota_aconselhamento, flag_fraude, cliente) "
                 "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?);";
    sqlite3_stmt *stmt = NULL;

    if (sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, NULL) != SQLITE_OK) {
        cerr << "[ERRO] " << sqlite3_errmsg(db) << endl;
        return false;
    }

    // Campos do cadastro simplificado (sempre preenchidos).
    string tipo(1, p.getTipo());
    int rc = SQLITE_OK;
    rc |= sqlite3_bind_text(stmt, 1, p.getMesAno().c_str(), -1, SQLITE_TRANSIENT);
    rc |= sqlite3_bind_text(stmt, 2, tipo.c_str(), -1, SQLITE_TRANSIENT);
    rc |= sqlite3_bind_double(stmt, 3, p.getRenda());
    rc |= sqlite3_bind_double(stmt, 4, p.getScore());
    rc |= sqlite3_bind_text(stmt, 6, p.getNivelEstresse().c_str(), -1, SQLITE_TRANSIENT);
    rc |= sqlite3_bind_text(stmt, 7, p.getCategoria().c_str(), -1, SQLITE_TRANSIENT);
    rc |= sqlite3_bind_double(stmt, 8, p.getGastoTotal());
    rc |= sqlite3_bind_text(stmt, 22, p.getCliente().c_str(), -1, SQLITE_TRANSIENT);

    // Campos so do detalhado. No simplificado ficam NULL (o Python estima).
    if (p.getTipo() == 'D') {
        rc |= sqlite3_bind_text(stmt, 5, p.getTipoRenda().c_str(), -1, SQLITE_TRANSIENT);
        rc |= sqlite3_bind_double(stmt, 9, p.getTaxaEndividamento());
        rc |= sqlite3_bind_double(stmt, 10, p.getPagamentoEmprestimo());
        rc |= sqlite3_bind_double(stmt, 11, p.getAluguel());
        rc |= sqlite3_bind_double(stmt, 12, p.getValorInvestido());
        rc |= sqlite3_bind_double(stmt, 13, p.getFundoEmergencia());
        rc |= sqlite3_bind_int(stmt, 14, p.getQtdAssinaturas());
        rc |= sqlite3_bind_int(stmt, 15, p.getQtdTransacoes());
        rc |= sqlite3_bind_double(stmt, 16, p.getTaxaPoupanca());
        rc |= sqlite3_bind_double(stmt, 17, p.getMetaOrcamento());
        rc |= sqlite3_bind_text(stmt, 18, p.getCenarioEconomico().c_str(), -1, SQLITE_TRANSIENT);
        rc |= sqlite3_bind_text(stmt, 19, p.getFluxoCaixa().c_str(), -1, SQLITE_TRANSIENT);
        rc |= sqlite3_bind_double(stmt, 20, p.getNotaAconselhamento());
        rc |= sqlite3_bind_int(stmt, 21, p.getFlagFraude());
    }
    // (Parametros sem bind ficam NULL.)

    if (rc != SQLITE_OK) {
        cerr << "[ERRO] Falha ao preparar os dados do perfil: " << sqlite3_errmsg(db) << endl;
        sqlite3_finalize(stmt);
        return false;
    }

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
    p.setCliente(textoColuna(stmt, 22));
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

    if (sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, NULL) != SQLITE_OK) {
        cerr << "[ERRO] " << sqlite3_errmsg(db) << endl;
        return false;
    }

    sqlite3_bind_int(stmt, 1, id);
    int rc = sqlite3_step(stmt);
    if (rc == SQLITE_ROW) {
        perfil = lePerfil(stmt);
        achou = true;
    } else if (rc != SQLITE_DONE) {      // SQLITE_DONE = ID nao existe.
        cerr << "[ERRO] " << sqlite3_errmsg(db) << endl;
    }
    sqlite3_finalize(stmt);
    return achou;
}

// ------------------------------------------------------------
// excluiPerfil: remove pelo ID e renumera os seguintes, numa
// transacao so. Retorna false se o ID nao existir ou der erro.
// ------------------------------------------------------------
bool GerenciadorFinanceiro::excluiPerfil(int id) {
    if (sqlite3_exec(db, "BEGIN;", NULL, NULL, NULL) != SQLITE_OK) {
        cerr << "[ERRO] " << sqlite3_errmsg(db) << endl;
        return false;
    }

    sqlite3_stmt *stmt = NULL;
    bool removido = false;
    if (sqlite3_prepare_v2(db, "DELETE FROM perfis WHERE id = ?;", -1, &stmt, NULL) == SQLITE_OK) {
        sqlite3_bind_int(stmt, 1, id);
        if (sqlite3_step(stmt) == SQLITE_DONE) {
            removido = (sqlite3_changes(db) > 0);
        } else {
            cerr << "[ERRO] " << sqlite3_errmsg(db) << endl;
        }
    } else {
        cerr << "[ERRO] " << sqlite3_errmsg(db) << endl;
    }
    sqlite3_finalize(stmt);

    bool ok = removido && renumeraIds();
    sqlite3_exec(db, ok ? "COMMIT;" : "ROLLBACK;", NULL, NULL, NULL);
    return ok;
}

// ------------------------------------------------------------
// arrumaIds: tira os buracos nos IDs ao abrir o banco.
// ------------------------------------------------------------
void GerenciadorFinanceiro::arrumaIds() {
    if (sqlite3_exec(db, "BEGIN;", NULL, NULL, NULL) != SQLITE_OK) {
        cerr << "[ERRO] " << sqlite3_errmsg(db) << endl;
        return;
    }
    bool ok = renumeraIds();
    sqlite3_exec(db, ok ? "COMMIT;" : "ROLLBACK;", NULL, NULL, NULL);
}

// ------------------------------------------------------------
// renumeraIds: deixa os IDs como 1..N e acerta o AUTOINCREMENT.
// Tem que ser chamada dentro de uma transacao.
// ------------------------------------------------------------
bool GerenciadorFinanceiro::renumeraIds() {
    // IDs atuais em ordem crescente.
    vector <int> ids;
    sqlite3_stmt *stmt = NULL;
    if (sqlite3_prepare_v2(db, "SELECT id FROM perfis ORDER BY id;", -1, &stmt, NULL) != SQLITE_OK) {
        cerr << "[ERRO] " << sqlite3_errmsg(db) << endl;
        return false;
    }
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        ids.push_back(sqlite3_column_int(stmt, 0));
    }
    sqlite3_finalize(stmt);

    // Ja estao continuos? Entao so o contador precisa ser acertado.
    bool continuo = true;
    for (unsigned i = 0; i < ids.size(); i++) {
        if (ids[i] != (int) i + 1) continuo = false;
    }

    bool ok = true;

    if (!continuo) {
        // 1o passo: novo ID negativo, para nao colidir.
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

    if (!ok) {
        cerr << "[ERRO] Falha ao renumerar os IDs: " << sqlite3_errmsg(db) << endl;
    }
    return ok;
}

// ------------------------------------------------------------
// existeMes: true se o cliente ja tem perfil nesse mes/ano.
// ------------------------------------------------------------
bool GerenciadorFinanceiro::existeMes(string cliente, string mesAno) {
    string sql = "SELECT 1 FROM perfis WHERE cliente = ? COLLATE NOCASE AND mes_ano = ?;";
    sqlite3_stmt *stmt = NULL;
    bool existe = false;

    if (sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, NULL) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, cliente.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_text(stmt, 2, mesAno.c_str(), -1, SQLITE_TRANSIENT);
        existe = (sqlite3_step(stmt) == SQLITE_ROW);
    } else {
        cerr << "[ERRO] " << sqlite3_errmsg(db) << endl;
    }
    sqlite3_finalize(stmt);
    return existe;
}

// ------------------------------------------------------------
// montaHistoricoGastos: "mes:gasto;mes:gasto;..." do mesmo cliente
// ate o mes do perfil escolhido, em ordem. mes = ano*12 + mes, para
// a reta respeitar meses pulados.
// ------------------------------------------------------------
string GerenciadorFinanceiro::montaHistoricoGastos(const PerfilFinanceiro &perfil) {
    string historico = "";
    // Data como AAAAMM para comparar (ex: 10/2026 -> 202610).
    string sql = "SELECT CAST(substr(mes_ano, 4, 4) AS INTEGER) * 12 + "
                 "CAST(substr(mes_ano, 1, 2) AS INTEGER), gasto_total FROM perfis "
                 "WHERE cliente = ? COLLATE NOCASE "
                 "AND substr(mes_ano, 4, 4) || substr(mes_ano, 1, 2) <= ? "
                 "ORDER BY substr(mes_ano, 4, 4), substr(mes_ano, 1, 2), id;";
    string mesAno = perfil.getMesAno();
    string limite = mesAno.substr(3, 4) + mesAno.substr(0, 2);
    sqlite3_stmt *stmt = NULL;

    if (sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, NULL) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, perfil.getCliente().c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_text(stmt, 2, limite.c_str(), -1, SQLITE_TRANSIENT);
        while (sqlite3_step(stmt) == SQLITE_ROW) {
            if (!historico.empty()) historico += ";";
            historico += to_string(sqlite3_column_int(stmt, 0)) + ":" +
                         to_string(sqlite3_column_double(stmt, 1));
        }
    } else {
        cerr << "[ERRO] " << sqlite3_errmsg(db) << endl;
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
    dados = perfil.getDadosFormatados() + "|" + montaHistoricoGastos(perfil);
    return true;
}
