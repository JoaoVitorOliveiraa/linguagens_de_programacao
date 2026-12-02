// ============================================================
// Arquivo: gerenciador_financeiro.cpp
// Descricao: Implementacao das operacoes de banco de dados
//            SQLite (com prepared statements) e da ponte
//            nativa entre C++ e Python via Python C API.
// ============================================================

#include "gerenciador_financeiro.h"

// ------------------------------------------------------------
// textoColuna: le uma coluna TEXT do SQLite com seguranca,
// devolvendo "" quando o valor armazenado for NULL.
// ------------------------------------------------------------
static string textoColuna(sqlite3_stmt* stmt, int coluna) {
    const unsigned char* texto = sqlite3_column_text(stmt, coluna);
    return texto ? string((const char*)texto) : string("");
}

// ------------------------------------------------------------
// Construtor: abre o banco SQLite e garante que a tabela
// "perfis" exista com todas as 22 colunas necessarias.
// ------------------------------------------------------------
GerenciadorFinanceiro::GerenciadorFinanceiro(string nomeBanco)
    : nomeArquivoBanco(nomeBanco) {
    sqlite3* db = NULL;
    if (sqlite3_open(nomeArquivoBanco.c_str(), &db) == SQLITE_OK) {
        string sql = "CREATE TABLE IF NOT EXISTS perfis ("
                     "id INTEGER PRIMARY KEY AUTOINCREMENT, "
                     "mes_ano TEXT, tipo TEXT, renda REAL, score REAL, income_type TEXT, "
                     "nivelEstresse TEXT, categoriaPrincipal TEXT, gastoTotal REAL, "
                     "debt_to_income_ratio REAL, loan_payment REAL, rent_or_mortgage REAL, "
                     "investment_amount REAL, emergency_fund REAL, subscription_services INTEGER, "
                     "transaction_count INTEGER, savings_rate REAL, budget_goal REAL, "
                     "financial_scenario TEXT, cash_flow_status TEXT, "
                     "financial_advice_score REAL, fraud_flag INTEGER);";
        sqlite3_exec(db, sql.c_str(), 0, 0, 0);
    }
    if (db != NULL) {
        sqlite3_close(db);
    }
}

// ------------------------------------------------------------
// inserirPerfil: insere um objeto PerfilFinanceiro no SQLite
// utilizando sqlite3_prepare_v2 e bind seguro de parametros.
// ------------------------------------------------------------
bool GerenciadorFinanceiro::inserirPerfil(const PerfilFinanceiro& p) {
    sqlite3* db = NULL;
    bool sucesso = false;

    if (sqlite3_open(nomeArquivoBanco.c_str(), &db) == SQLITE_OK) {
        string sql = "INSERT INTO perfis (mes_ano, tipo, renda, score, income_type, "
                     "nivelEstresse, categoriaPrincipal, gastoTotal, debt_to_income_ratio, "
                     "loan_payment, rent_or_mortgage, investment_amount, emergency_fund, "
                     "subscription_services, transaction_count, savings_rate, budget_goal, "
                     "financial_scenario, cash_flow_status, financial_advice_score, fraud_flag) "
                     "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?);";

        sqlite3_stmt* stmt = NULL;

        if (sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, NULL) == SQLITE_OK) {
            sqlite3_bind_text(stmt, 1, p.getMesAno().c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_bind_text(stmt, 2, p.getTipo().c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_bind_double(stmt, 3, p.getRenda());
            sqlite3_bind_double(stmt, 4, p.getScore());
            sqlite3_bind_text(stmt, 5, p.getIncomeType().c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_bind_text(stmt, 6, p.getNivelEstresse().c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_bind_text(stmt, 7, p.getCategoriaPrincipal().c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_bind_double(stmt, 8, p.getGastoTotal());
            sqlite3_bind_double(stmt, 9, p.getDebtToIncomeRatio());
            sqlite3_bind_double(stmt, 10, p.getLoanPayment());
            sqlite3_bind_double(stmt, 11, p.getRentOrMortgage());
            sqlite3_bind_double(stmt, 12, p.getInvestmentAmount());
            sqlite3_bind_double(stmt, 13, p.getEmergencyFund());
            sqlite3_bind_int(stmt, 14, p.getSubscriptionServices());
            sqlite3_bind_int(stmt, 15, p.getTransactionCount());
            sqlite3_bind_double(stmt, 16, p.getSavingsRate());
            sqlite3_bind_double(stmt, 17, p.getBudgetGoal());
            sqlite3_bind_text(stmt, 18, p.getFinancialScenario().c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_bind_text(stmt, 19, p.getCashFlowStatus().c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_bind_double(stmt, 20, p.getFinancialAdviceScore());
            sqlite3_bind_int(stmt, 21, p.getFraudFlag());

            if (sqlite3_step(stmt) == SQLITE_DONE) {
                sucesso = true;
            }
        }
        if (stmt != NULL) {
            sqlite3_finalize(stmt);
        }
    }

    if (db != NULL) {
        sqlite3_close(db);
    }
    return sucesso;
}

// ------------------------------------------------------------
// buscarTodosPerfis: consulta todos os registros cadastrados
// no banco e retorna um vector de objetos PerfilFinanceiro.
// ------------------------------------------------------------
vector<PerfilFinanceiro> GerenciadorFinanceiro::buscarTodosPerfis() {
    vector<PerfilFinanceiro> lista;
    sqlite3* db = NULL;

    if (sqlite3_open(nomeArquivoBanco.c_str(), &db) == SQLITE_OK) {
        string sql = "SELECT id, mes_ano, tipo, renda, gastoTotal, score, "
                     "categoriaPrincipal, nivelEstresse FROM perfis ORDER BY id ASC;";
        sqlite3_stmt* stmt = NULL;

        if (sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, NULL) == SQLITE_OK) {
            while (sqlite3_step(stmt) == SQLITE_ROW) {
                PerfilFinanceiro p;
                p.setId(sqlite3_column_int(stmt, 0));

                const unsigned char* mes = sqlite3_column_text(stmt, 1);
                const unsigned char* tipo = sqlite3_column_text(stmt, 2);
                const unsigned char* cat = sqlite3_column_text(stmt, 6);
                const unsigned char* est = sqlite3_column_text(stmt, 7);

                p.setMesAno(mes ? (const char*)mes : "");
                p.setTipo(tipo ? (const char*)tipo : "S");
                p.setRenda(sqlite3_column_double(stmt, 3));
                p.setGastoTotal(sqlite3_column_double(stmt, 4));
                p.setScore(sqlite3_column_double(stmt, 5));
                p.setCategoriaPrincipal(cat ? (const char*)cat : "");
                p.setNivelEstresse(est ? (const char*)est : "");

                lista.push_back(p);
            }
        }
        if (stmt != NULL) {
            sqlite3_finalize(stmt);
        }
    }

    if (db != NULL) {
        sqlite3_close(db);
    }
    return lista;
}

// ------------------------------------------------------------
// excluirPerfil: remove um registro pelo ID usando prepared
// statement e verifica se alguma linha foi realmente afetada.
// ------------------------------------------------------------
bool GerenciadorFinanceiro::excluirPerfil(int id) {
    sqlite3* db = NULL;
    bool removido = false;

    if (sqlite3_open(nomeArquivoBanco.c_str(), &db) == SQLITE_OK) {
        string sql = "DELETE FROM perfis WHERE id = ?;";
        sqlite3_stmt* stmt = NULL;

        if (sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, NULL) == SQLITE_OK) {
            sqlite3_bind_int(stmt, 1, id);

            if (sqlite3_step(stmt) == SQLITE_DONE && sqlite3_changes(db) > 0) {
                removido = true;
            }
        }
        if (stmt != NULL) {
            sqlite3_finalize(stmt);
        }
    }

    if (db != NULL) {
        sqlite3_close(db);
    }
    return removido;
}

// ============================================================
// Integracao com Python via Python C API
// ============================================================

// ------------------------------------------------------------
// obterHistoricoGastos: coleta todos os valores de gastoTotal
// registrados no banco em ordem cronologica (ano, depois mes,
// a partir do campo mes_ano no formato MM/AAAA; empates pelo
// ID) e formata como string separada por ';' para a Regressao
// Linear Simples.
// ------------------------------------------------------------
string GerenciadorFinanceiro::obterHistoricoGastos(sqlite3* db) {
    string historico = "";
    string sql = "SELECT gastoTotal FROM perfis "
                 "ORDER BY CAST(substr(mes_ano, 4, 4) AS INTEGER), "
                 "CAST(substr(mes_ano, 1, 2) AS INTEGER), id;";
    sqlite3_stmt* stmt = NULL;

    if (sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, NULL) == SQLITE_OK) {
        bool primeiro = true;
        while (sqlite3_step(stmt) == SQLITE_ROW) {
            double gasto = sqlite3_column_double(stmt, 0);
            if (!primeiro) {
                historico += ";";
            }
            historico += to_string(gasto);
            primeiro = false;
        }
    }
    if (stmt != NULL) {
        sqlite3_finalize(stmt);
    }
    return historico;
}

// ------------------------------------------------------------
// obterDadosParaPrevisao: busca os dados do perfil solicitado
// e anexa o historico de gastos no formato:
// "<features_separadas_por_virgula>|<gasto1;gasto2;...>"
// ------------------------------------------------------------
string GerenciadorFinanceiro::obterDadosParaPrevisao(int id) {
    sqlite3* db = NULL;
    string dados = "Erro: Perfil com ID " + to_string(id) + " nao encontrado.";

    if (sqlite3_open(nomeArquivoBanco.c_str(), &db) == SQLITE_OK) {
        string sql = "SELECT tipo, renda, gastoTotal, score, categoriaPrincipal, nivelEstresse, "
                     "savings_rate, budget_goal, financial_scenario, debt_to_income_ratio, "
                     "loan_payment, investment_amount, subscription_services, emergency_fund, "
                     "transaction_count, income_type, rent_or_mortgage, cash_flow_status, "
                     "financial_advice_score, fraud_flag FROM perfis WHERE id = ?;";
        sqlite3_stmt* stmt = NULL;

        if (sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, NULL) == SQLITE_OK) {
            sqlite3_bind_int(stmt, 1, id);

            if (sqlite3_step(stmt) == SQLITE_ROW) {
                string tipo = textoColuna(stmt, 0);
                double renda = sqlite3_column_double(stmt, 1);
                double gasto = sqlite3_column_double(stmt, 2);
                double score = sqlite3_column_double(stmt, 3);
                string cat = textoColuna(stmt, 4);
                string est = textoColuna(stmt, 5);

                string payloadPerfil;
                if (tipo == "S") {
                    // Modo Simplificado: 5 campos principais
                    payloadPerfil = to_string(renda) + "," + to_string(gasto) + "," +
                                    to_string(score) + "," + cat + "," + est;
                } else {
                    // Modo Detalhado: todas as 19 features
                    double savings = sqlite3_column_double(stmt, 6);
                    double budget = sqlite3_column_double(stmt, 7);
                    string scenario = textoColuna(stmt, 8);
                    double dirt = sqlite3_column_double(stmt, 9);
                    double loan = sqlite3_column_double(stmt, 10);
                    double invest = sqlite3_column_double(stmt, 11);
                    int subs = sqlite3_column_int(stmt, 12);
                    double fund = sqlite3_column_double(stmt, 13);
                    int trans = sqlite3_column_int(stmt, 14);
                    string inc_type = textoColuna(stmt, 15);
                    double rent = sqlite3_column_double(stmt, 16);
                    string flow = textoColuna(stmt, 17);
                    double advice = sqlite3_column_double(stmt, 18);
                    int fraud = sqlite3_column_int(stmt, 19);

                    payloadPerfil = to_string(renda) + "," + to_string(gasto) + "," + to_string(score) + "," +
                                    cat + "," + est + "," + to_string(savings) + "," + to_string(budget) + "," +
                                    scenario + "," + to_string(dirt) + "," + to_string(loan) + "," +
                                    to_string(invest) + "," + to_string(subs) + "," + to_string(fund) + "," +
                                    to_string(trans) + "," + inc_type + "," + to_string(rent) + "," +
                                    flow + "," + to_string(advice) + "," + to_string(fraud);
                }

                string historico = obterHistoricoGastos(db);
                dados = payloadPerfil + "|" + historico;
            }
        }
        if (stmt != NULL) {
            sqlite3_finalize(stmt);
        }
    }

    if (db != NULL) {
        sqlite3_close(db);
    }
    return dados;
}

// ------------------------------------------------------------
// configurarCaminhoPython: adiciona ao sys.path, uma unica vez,
// o diretorio atual (onde ficam motor_preditivo.py e os .pkl)
// e, no Windows/MSYS2, a pasta de pacotes do Python.
// ------------------------------------------------------------
void GerenciadorFinanceiro::configurarCaminhoPython() {
    static bool configurado = false;
    if (configurado) {
        return;
    }

    PyObject* sysPath = PySys_GetObject("path");  // referencia emprestada
    if (sysPath == NULL) {
        return;
    }

    PyObject* pDirAtual = PyUnicode_FromString(".");
    if (pDirAtual != NULL) {
        PyList_Insert(sysPath, 0, pDirAtual);
        Py_DECREF(pDirAtual);
    }

    #ifdef _WIN32
        PyObject* pWinPkg = PyUnicode_FromString("C:/msys64/ucrt64/lib/python3.10/site-packages");
        if (pWinPkg != NULL) {
            PyList_Append(sysPath, pWinPkg);
            Py_DECREF(pWinPkg);
        }
    #endif

    configurado = true;
}

// ------------------------------------------------------------
// chamarPython: importa o modulo motor_preditivo.py, invoca a
// funcao especificada passando a string de parametros e
// retorna o texto formatado produzido pelo Python.
// Toda referencia nova (PyObject*) e liberada com Py_DECREF,
// e os erros do interpretador sao exibidos com PyErr_Print.
// ------------------------------------------------------------
string GerenciadorFinanceiro::chamarPython(string nomeFuncaoPython, string parametro) {
    if (!Py_IsInitialized()) {
        return "Erro: O interpretador Python nao foi inicializado.";
    }

    configurarCaminhoPython();

    // 1) Importa o modulo (fica em cache em sys.modules apos a 1a vez).
    PyObject* pModule = PyImport_ImportModule("motor_preditivo");
    if (pModule == NULL) {
        PyErr_Print();
        return "Erro: Nao foi possivel importar motor_preditivo.py. "
               "Execute o programa a partir da pasta do projeto e confira as dependencias (pandas, scikit-learn, joblib).";
    }

    // 2) Obtem a funcao e confere se ela pode ser chamada.
    PyObject* pFunc = PyObject_GetAttrString(pModule, nomeFuncaoPython.c_str());
    if (pFunc == NULL || !PyCallable_Check(pFunc)) {
        if (PyErr_Occurred()) {
            PyErr_Print();
        }
        Py_XDECREF(pFunc);
        Py_DECREF(pModule);
        return "Erro: A funcao '" + nomeFuncaoPython + "' nao existe em motor_preditivo.py.";
    }

    // 3) Converte a string C++ para str do Python e monta a tupla de argumentos.
    PyObject* pArg = PyUnicode_FromString(parametro.c_str());
    if (pArg == NULL) {
        PyErr_Print();
        Py_DECREF(pFunc);
        Py_DECREF(pModule);
        return "Erro: Falha ao converter os dados do perfil para o Python.";
    }
    PyObject* pArgs = PyTuple_Pack(1, pArg);  // a tupla ganha sua propria referencia
    Py_DECREF(pArg);

    // 4) Chama a funcao e converte o retorno (str) de volta para std::string.
    PyObject* pValue = (pArgs != NULL) ? PyObject_CallObject(pFunc, pArgs) : NULL;
    Py_XDECREF(pArgs);

    string resultado = "Erro: Falha ao executar a funcao no modulo Python.";
    if (pValue != NULL) {
        const char* texto = PyUnicode_Check(pValue) ? PyUnicode_AsUTF8(pValue) : NULL;
        if (texto != NULL) {
            resultado = texto;
        } else {
            if (PyErr_Occurred()) {
                PyErr_Print();
            }
            resultado = "Erro: O modulo Python retornou um valor que nao e texto.";
        }
        Py_DECREF(pValue);
    } else {
        PyErr_Print();
    }

    Py_DECREF(pFunc);
    Py_DECREF(pModule);
    return resultado;
}

// ------------------------------------------------------------
// preverGastosPython: coordena a consulta ao SQLite e a
// chamada ao motor preditivo em Python, exibindo o resultado.
// ------------------------------------------------------------
void GerenciadorFinanceiro::preverGastosPython(int id) {
    string dados = obterDadosParaPrevisao(id);
    if (dados.find("Erro:") == 0) {
        cout << "\n  [!] " << dados << "\n";
        return;
    }

    string resultado = chamarPython("prever", dados);
    cout << "\n" << resultado << "\n";
}