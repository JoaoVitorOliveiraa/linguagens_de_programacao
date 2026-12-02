// ============================================================
// Arquivo: gerenciador_financeiro.h
// Descricao: Definicao da classe GerenciadorFinanceiro,
//            responsavel pela persistencia em SQLite (CRUD) e
//            pela comunicacao nativa com o modulo Python via
//            Python C API (<Python.h>).
// ============================================================

#ifndef GERENCIADOR_FINANCEIRO_H
#define GERENCIADOR_FINANCEIRO_H

#include <iostream>
#include <string>
#include <vector>
#include <sqlite3.h>
#include <Python.h>
#include "perfil_financeiro.h"

using namespace std;

class GerenciadorFinanceiro {
public:
    // Construtor: recebe o nome do arquivo SQLite e cria a tabela se nao existir.
    GerenciadorFinanceiro(string nomeBanco);

    // Operacoes CRUD no SQLite
    bool inserirPerfil(const PerfilFinanceiro& perfil);
    vector<PerfilFinanceiro> buscarTodosPerfis();
    bool excluirPerfil(int id);

    // Integracao nativa com Python para Regressao Linear + Machine Learning
    void preverGastosPython(int id);

private:
    string nomeArquivoBanco;

    // Metodos auxiliares privados
    string obterHistoricoGastos(sqlite3* db);
    string obterDadosParaPrevisao(int id);
    void configurarCaminhoPython();
    string chamarPython(string nomeFuncaoPython, string parametro);
};

#endif