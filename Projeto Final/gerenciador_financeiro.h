// ============================================================
// Arquivo: gerenciador_financeiro.h
// Descricao: Classe GerenciadorFinanceiro (tabela "perfis"
//            no SQLite).
// ============================================================

#ifndef GERENCIADOR_FINANCEIRO_H // Guarda de inclusao.
#define GERENCIADOR_FINANCEIRO_H

#include <iostream>
#include <string>
#include <vector>
#include <sqlite3.h>
#include "perfil_financeiro.h"

using namespace std;

class GerenciadorFinanceiro {
public:
    // Construtor: abre o banco e cria a tabela se preciso.
    GerenciadorFinanceiro(string);

    // Destrutor: fecha o banco.
    ~GerenciadorFinanceiro();

    // Operacoes no banco.
    bool inserePerfil(const PerfilFinanceiro &);
    vector <PerfilFinanceiro> buscaPerfis();
    bool buscaPerfil(int, PerfilFinanceiro &);
    bool excluiPerfil(int);

    // Monta "dados do perfil|gasto1;gasto2;..." para o Python.
    // Retorna false se o ID nao existir.
    bool buscaDadosPrevisao(int, string &);

private:
    sqlite3 *db;                 // Conexao com o banco.
    string nomeBanco;            // Nome do arquivo .db.

    // Cria a tabela perfis.
    bool criaTabela();

    // Renumera os IDs como 1..N (chamar dentro de uma transacao).
    bool renumeraIds();
    void arrumaIds();

    // Copia proibida: duas copias fechariam o mesmo banco.
    GerenciadorFinanceiro(const GerenciadorFinanceiro &);
    GerenciadorFinanceiro &operator=(const GerenciadorFinanceiro &);

    // Gastos de todos os perfis em ordem de mes/ano.
    string montaHistoricoGastos();

    // Le uma linha do SELECT e cria o perfil.
    PerfilFinanceiro lePerfil(sqlite3_stmt *);
};

#endif                           // Fim da guarda de inclusao.
