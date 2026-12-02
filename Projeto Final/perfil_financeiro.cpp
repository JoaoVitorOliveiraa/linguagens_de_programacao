// ============================================================
// Arquivo: perfil_financeiro.cpp
// Descricao: Implementacao do construtor, getters e setters
//            encapsulados da classe PerfilFinanceiro.
// ============================================================

#include "perfil_financeiro.h"

// ------------------------------------------------------------
// Construtor padrao: inicializa os atributos numericos com 0
// e as categorias textuais com valores padrao validos do modelo.
// ------------------------------------------------------------
PerfilFinanceiro::PerfilFinanceiro() {
    id = -1;
    mesAno = "01/2026";
    tipo = "S";

    renda = 0.0;
    score = 0.0;
    gastoTotal = 0.0;
    debt_to_income_ratio = 0.0;
    loan_payment = 0.0;
    rent_or_mortgage = 0.0;
    investment_amount = 0.0;
    emergency_fund = 0.0;
    subscription_services = 0;
    transaction_count = 0;
    savings_rate = 0.0;
    budget_goal = 0.0;
    financial_advice_score = 50.0;
    fraud_flag = 0;

    income_type = "Salary";
    nivelEstresse = "Low";
    categoriaPrincipal = "Rent";
    financial_scenario = "normal";
    cash_flow_status = "Positive";
}

// ============================================================
// Getters
// ============================================================
int PerfilFinanceiro::getId() const { return id; }
string PerfilFinanceiro::getMesAno() const { return mesAno; }
string PerfilFinanceiro::getTipo() const { return tipo; }

double PerfilFinanceiro::getRenda() const { return renda; }
double PerfilFinanceiro::getScore() const { return score; }
string PerfilFinanceiro::getIncomeType() const { return income_type; }
string PerfilFinanceiro::getNivelEstresse() const { return nivelEstresse; }
string PerfilFinanceiro::getCategoriaPrincipal() const { return categoriaPrincipal; }

double PerfilFinanceiro::getGastoTotal() const { return gastoTotal; }
double PerfilFinanceiro::getDebtToIncomeRatio() const { return debt_to_income_ratio; }
double PerfilFinanceiro::getLoanPayment() const { return loan_payment; }
double PerfilFinanceiro::getRentOrMortgage() const { return rent_or_mortgage; }

double PerfilFinanceiro::getInvestmentAmount() const { return investment_amount; }
double PerfilFinanceiro::getEmergencyFund() const { return emergency_fund; }
int PerfilFinanceiro::getSubscriptionServices() const { return subscription_services; }
int PerfilFinanceiro::getTransactionCount() const { return transaction_count; }
double PerfilFinanceiro::getSavingsRate() const { return savings_rate; }
double PerfilFinanceiro::getBudgetGoal() const { return budget_goal; }
string PerfilFinanceiro::getFinancialScenario() const { return financial_scenario; }
string PerfilFinanceiro::getCashFlowStatus() const { return cash_flow_status; }

double PerfilFinanceiro::getFinancialAdviceScore() const { return financial_advice_score; }
int PerfilFinanceiro::getFraudFlag() const { return fraud_flag; }

// ============================================================
// Setters
// ============================================================
void PerfilFinanceiro::setId(int novoId) { id = novoId; }
void PerfilFinanceiro::setMesAno(string novoMesAno) { mesAno = novoMesAno; }
void PerfilFinanceiro::setTipo(string novoTipo) { tipo = novoTipo; }

void PerfilFinanceiro::setRenda(double novaRenda) {
    renda = (novaRenda >= 0.0) ? novaRenda : 0.0;
}

void PerfilFinanceiro::setScore(double novoScore) {
    if (novoScore < 0.0) score = 0.0;
    else if (novoScore > 1000.0) score = 1000.0;
    else score = novoScore;
}

void PerfilFinanceiro::setIncomeType(string novoIncomeType) { income_type = novoIncomeType; }
void PerfilFinanceiro::setNivelEstresse(string novoNivel) { nivelEstresse = novoNivel; }
void PerfilFinanceiro::setCategoriaPrincipal(string novaCategoria) { categoriaPrincipal = novaCategoria; }

void PerfilFinanceiro::setGastoTotal(double novoGasto) {
    gastoTotal = (novoGasto >= 0.0) ? novoGasto : 0.0;
}

void PerfilFinanceiro::setDebtToIncomeRatio(double novaTaxa) {
    debt_to_income_ratio = (novaTaxa >= 0.0) ? novaTaxa : 0.0;
}

void PerfilFinanceiro::setLoanPayment(double novoPagamento) {
    loan_payment = (novoPagamento >= 0.0) ? novoPagamento : 0.0;
}

void PerfilFinanceiro::setRentOrMortgage(double novoAluguel) {
    rent_or_mortgage = (novoAluguel >= 0.0) ? novoAluguel : 0.0;
}

void PerfilFinanceiro::setInvestmentAmount(double novoInvestimento) {
    investment_amount = (novoInvestimento >= 0.0) ? novoInvestimento : 0.0;
}

void PerfilFinanceiro::setEmergencyFund(double novoFundo) {
    emergency_fund = (novoFundo >= 0.0) ? novoFundo : 0.0;
}

void PerfilFinanceiro::setSubscriptionServices(int novasAssinaturas) {
    subscription_services = (novasAssinaturas >= 0) ? novasAssinaturas : 0;
}

void PerfilFinanceiro::setTransactionCount(int novasTransacoes) {
    transaction_count = (novasTransacoes >= 0) ? novasTransacoes : 0;
}

void PerfilFinanceiro::setSavingsRate(double novaTaxaPoupanca) {
    savings_rate = novaTaxaPoupanca;
}

void PerfilFinanceiro::setBudgetGoal(double novaMeta) {
    budget_goal = (novaMeta >= 0.0) ? novaMeta : 0.0;
}

void PerfilFinanceiro::setFinancialScenario(string novoCenario) { financial_scenario = novoCenario; }
void PerfilFinanceiro::setCashFlowStatus(string novoFluxo) { cash_flow_status = novoFluxo; }

void PerfilFinanceiro::setFinancialAdviceScore(double novoAdviceScore) {
    financial_advice_score = novoAdviceScore;
}

void PerfilFinanceiro::setFraudFlag(int novaFlag) {
    fraud_flag = (novaFlag == 1) ? 1 : 0;
}