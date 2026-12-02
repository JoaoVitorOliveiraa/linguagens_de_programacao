// ============================================================
// Arquivo: perfil_financeiro.h
// Descricao: Definicao da classe PerfilFinanceiro, que encapsula
//            todos os dados financeiros de um cliente (modo
//            simplificado ou detalhado) como atributos privados,
//            oferecendo metodos get e set com validacao.
// ============================================================

#ifndef PERFIL_FINANCEIRO_H
#define PERFIL_FINANCEIRO_H

#include <string>

using namespace std;

class PerfilFinanceiro {
public:
    // Construtor padrao: inicializa os atributos com valores seguros.
    PerfilFinanceiro();

    // ---- Metodos Getters (constantes) ----
    int getId() const;
    string getMesAno() const;
    string getTipo() const;

    // Bloco 1: Perfil do Cliente
    double getRenda() const;
    double getScore() const;
    string getIncomeType() const;
    string getNivelEstresse() const;
    string getCategoriaPrincipal() const;

    // Bloco 2: Dividas e Custos Fixos
    double getGastoTotal() const;
    double getDebtToIncomeRatio() const;
    double getLoanPayment() const;
    double getRentOrMortgage() const;

    // Bloco 3: Comportamento Financeiro
    double getInvestmentAmount() const;
    double getEmergencyFund() const;
    int getSubscriptionServices() const;
    int getTransactionCount() const;
    double getSavingsRate() const;
    double getBudgetGoal() const;
    string getFinancialScenario() const;
    string getCashFlowStatus() const;

    // Atributos complementares do modelo
    double getFinancialAdviceScore() const;
    int getFraudFlag() const;

    // ---- Metodos Setters ----
    void setId(int novoId);
    void setMesAno(string novoMesAno);
    void setTipo(string novoTipo);

    void setRenda(double novaRenda);
    void setScore(double novoScore);
    void setIncomeType(string novoIncomeType);
    void setNivelEstresse(string novoNivel);
    void setCategoriaPrincipal(string novaCategoria);

    void setGastoTotal(double novoGasto);
    void setDebtToIncomeRatio(double novaTaxa);
    void setLoanPayment(double novoPagamento);
    void setRentOrMortgage(double novoAluguel);

    void setInvestmentAmount(double novoInvestimento);
    void setEmergencyFund(double novoFundo);
    void setSubscriptionServices(int novasAssinaturas);
    void setTransactionCount(int novasTransacoes);
    void setSavingsRate(double novaTaxaPoupanca);
    void setBudgetGoal(double novaMeta);
    void setFinancialScenario(string novoCenario);
    void setCashFlowStatus(string novoFluxo);

    void setFinancialAdviceScore(double novoAdviceScore);
    void setFraudFlag(int novaFlag);

private:
    int id;
    string mesAno;
    string tipo;

    // Bloco 1
    double renda;
    double score;
    string income_type;
    string nivelEstresse;
    string categoriaPrincipal;

    // Bloco 2
    double gastoTotal;
    double debt_to_income_ratio;
    double loan_payment;
    double rent_or_mortgage;

    // Bloco 3
    double investment_amount;
    double emergency_fund;
    int subscription_services;
    int transaction_count;
    double savings_rate;
    double budget_goal;
    string financial_scenario;
    string cash_flow_status;

    // Complementares
    double financial_advice_score;
    int fraud_flag;
};

#endif