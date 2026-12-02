// ============================================================
// Arquivo: gerenciador_financeiro.h
// Descricao: Definicao da classe GerenciadorFinanceiro,
//            responsavel pela persistencia dos perfis no banco
//            SQLite (tabela "perfis"): insercao, listagem,
//            busca e exclusao, alem da montagem da string de
//            dados (perfil + historico de gastos) enviada ao
//            motor preditivo em Python.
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
    // Construtor: abre (ou cria) o arquivo do banco e a tabela "perfis".
    GerenciadorFinanceiro(string);

    // Destrutor: fecha a conexao com o banco.
    ~GerenciadorFinanceiro();

    // Operacoes CRUD no SQLite.
    bool inserePerfil(const PerfilFinanceiro &);
    vector <PerfilFinanceiro> buscaPerfis();
    bool buscaPerfil(int, PerfilFinanceiro &);
    bool excluiPerfil(int);

    // Monta "<dados do perfil>|<gasto1;gasto2;...>" para o Python.
    // Retorna false se o ID nao existir.
    bool buscaDadosPrevisao(int, string &);

private:
    sqlite3 *db;                 // Conexao aberta com o banco.
    string nomeBanco;            // Nome do arquivo .db.

    // Cria a tabela "perfis" caso ela ainda nao exista.
    bool criaTabela();

    // Le os gastos de todos os perfis em ordem cronologica (MM/AAAA).
    string montaHistoricoGastos();

    // Converte a linha atual de um SELECT * em um PerfilFinanceiro.
    PerfilFinanceiro lePerfil(sqlite3_stmt *);
};

#endif                           // Fim da guarda de inclusao.
