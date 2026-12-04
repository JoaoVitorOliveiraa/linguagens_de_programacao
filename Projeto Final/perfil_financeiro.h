// ============================================================
// Arquivo: perfil_financeiro.h
// Descricao: Classe PerfilFinanceiro (dados de um cliente
//            em um mes).
// ============================================================

#ifndef PERFIL_FINANCEIRO_H      // Guarda de inclusao.
#define PERFIL_FINANCEIRO_H

#include <iostream>
#include <string>

using namespace std;

class PerfilFinanceiro {
public:
    // Construtor padrao.
    PerfilFinanceiro();

    // Dados separados por virgula para o Python (5 ou 19 campos).
    string getDadosFormatados() const;

    // Metodos get
    int getId() const;
    string getCliente() const;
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

    // Metodos set
    void setId(int);
    void setCliente(string);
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
    int id;                      // Chave primaria no SQLite (um registro).
    string cliente;              // Nome/codigo do cliente (junta os meses dele).
    string mesAno;               // Mes de referencia no formato MM/AAAA.
    char tipo;                   // 'S' = simplificado | 'D' = detalhado.

    // Bloco 1: Perfil do Cliente
    double renda;                // Renda mensal (R$).
    double score;                // Score de credito (0 a 1000).
    string tipoRenda;            // Salary, Freelance ou Mixed.
    string nivelEstresse;        // Low, Medium ou High.
    string categoria;            // Categoria principal de gasto.

    // Bloco 2: Dividas e Custos Fixos
    double gastoTotal;           // Gasto total do mes (R$).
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

    // Retorna 0 (com aviso) se o valor for negativo.
    double verificaNaoNegativo(double, string) const;
};

#endif                           // Fim da guarda de inclusao.
