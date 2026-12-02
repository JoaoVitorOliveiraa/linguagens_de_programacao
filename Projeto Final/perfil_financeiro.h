// ============================================================
// Arquivo: perfil_financeiro.h
// Descricao: Definicao da classe PerfilFinanceiro, que encapsula
//            os dados financeiros de um cliente em um mes de
//            referencia. O perfil pode ser simplificado ('S'),
//            com 5 dados principais, ou detalhado ('D'), com
//            todas as 19 entradas usadas pelo modelo de ML.
//            Os atributos sao privados e acessados por metodos
//            get e set (os sets validam os valores recebidos).
// ============================================================

#ifndef PERFIL_FINANCEIRO_H      // Guarda de inclusao.
#define PERFIL_FINANCEIRO_H

#include <iostream>
#include <string>

using namespace std;

class PerfilFinanceiro {
public:
    // Construtor padrao: inicializa todos os atributos com valores validos.
    PerfilFinanceiro();

    // Monta a string enviada ao Python (5 campos no modo simplificado ou
    // 19 campos no detalhado), separados por virgula.
    string getDadosFormatados() const;

    // ---- Metodos get (constantes, pois nao alteram o objeto) ----
    int getId() const;
    string getMesAno() const;
    char getTipo() const;

    // Bloco 1: Perfil do Cliente
    double getRenda() const;
    double getScore() const;
    string getTipoRenda() const;
    string getNivelEstresse() const;
    string getCategoria() const;

    // Bloco 2: Dividas e Custos Fixos
    double getGastoTotal() const;
    double getTaxaEndividamento() const;
    double getPagamentoEmprestimo() const;
    double getAluguel() const;

    // Bloco 3: Comportamento Financeiro
    double getValorInvestido() const;
    double getFundoEmergencia() const;
    int getQtdAssinaturas() const;
    int getQtdTransacoes() const;
    double getTaxaPoupanca() const;
    double getMetaOrcamento() const;
    string getCenarioEconomico() const;
    string getFluxoCaixa() const;
    double getNotaAconselhamento() const;
    int getFlagFraude() const;

    // ---- Metodos set (com validacao dos valores recebidos) ----
    void setId(int);
    void setMesAno(string);
    void setTipo(char);

    void setRenda(double);
    void setScore(double);
    void setTipoRenda(string);
    void setNivelEstresse(string);
    void setCategoria(string);

    void setGastoTotal(double);
    void setTaxaEndividamento(double);
    void setPagamentoEmprestimo(double);
    void setAluguel(double);

    void setValorInvestido(double);
    void setFundoEmergencia(double);
    void setQtdAssinaturas(int);
    void setQtdTransacoes(int);
    void setTaxaPoupanca(double);
    void setMetaOrcamento(double);
    void setCenarioEconomico(string);
    void setFluxoCaixa(string);
    void setNotaAconselhamento(double);
    void setFlagFraude(int);

private:
    int id;                      // Chave primaria no SQLite.
    string mesAno;               // Mes de referencia no formato MM/AAAA.
    char tipo;                   // 'S' = simplificado | 'D' = detalhado.

    // Bloco 1: Perfil do Cliente
    double renda;                // Renda mensal (R$).
    double score;                // Score de credito (0 a 1000).
    string tipoRenda;            // Salary, Freelance ou Mixed.
    string nivelEstresse;        // Low, Medium ou High.
    string categoria;            // Categoria principal de gasto.

    // Bloco 2: Dividas e Custos Fixos
    double gastoTotal;           // Gasto total do mes (historico da regressao).
    double taxaEndividamento;    // Divida / renda (0 a 1).
    double pagamentoEmprestimo;  // Parcela mensal de emprestimos (R$).
    double aluguel;              // Aluguel ou financiamento imobiliario (R$).

    // Bloco 3: Comportamento Financeiro
    double valorInvestido;       // Valor investido no mes (R$).
    double fundoEmergencia;      // Reserva de emergencia (R$).
    int qtdAssinaturas;          // Quantidade de assinaturas ativas.
    int qtdTransacoes;           // Quantidade de transacoes no mes.
    double taxaPoupanca;         // Fracao da renda poupada (0 a 1).
    double metaOrcamento;        // Meta de orcamento mensal (R$).
    string cenarioEconomico;     // normal, inflation ou recession.
    string fluxoCaixa;           // Positive, Negative ou Neutral.
    double notaAconselhamento;   // Nota de aconselhamento financeiro (0 a 100).
    int flagFraude;              // 1 se houve suspeita de fraude, 0 caso contrario.

    // Metodo auxiliar: retorna o valor se nao for negativo, ou 0 com aviso.
    double verificaNaoNegativo(double, string) const;
};

#endif                           // Fim da guarda de inclusao.
