// ============================================================
// Arquivo: perfil_financeiro.cpp
// Descricao: Implementacao do construtor, da montagem da string
//            enviada ao Python e dos metodos get e set da
//            classe PerfilFinanceiro.
// ============================================================

#include "perfil_financeiro.h"

// ------------------------------------------------------------
// Construtor padrao: inicializa os atributos numericos com 0
// e os textuais com categorias validas para o modelo de ML.
// ------------------------------------------------------------
PerfilFinanceiro::PerfilFinanceiro()
    : id(-1), mesAno("01/2026"), tipo('S'),
      renda(0.0), score(0.0), tipoRenda("Salary"), nivelEstresse("Low"), categoria("Rent"),
      gastoTotal(0.0), taxaEndividamento(0.0), pagamentoEmprestimo(0.0), aluguel(0.0),
      valorInvestido(0.0), fundoEmergencia(0.0), qtdAssinaturas(0), qtdTransacoes(0),
      taxaPoupanca(0.0), metaOrcamento(0.0), cenarioEconomico("normal"), fluxoCaixa("Positive"),
      notaAconselhamento(50.0), flagFraude(0) {}

// ------------------------------------------------------------
// getDadosFormatados: monta a string que sera passada em
// memoria ao Python pela Python C API.
//   Simplificado: renda,gasto,score,categoria,estresse
//   Detalhado:    os 5 campos acima + os 14 campos restantes,
//                 na ordem esperada por motor_preditivo.prever.
// ------------------------------------------------------------
string PerfilFinanceiro::getDadosFormatados() const {
    string dados = to_string(renda) + "," + to_string(gastoTotal) + "," +
                   to_string(score) + "," + categoria + "," + nivelEstresse;

    if (tipo == 'S') {
        return dados;            // Modo simplificado: o Python estima o restante.
    }

    dados += "," + to_string(taxaPoupanca) + "," + to_string(metaOrcamento) + "," +
             cenarioEconomico + "," + to_string(taxaEndividamento) + "," +
             to_string(pagamentoEmprestimo) + "," + to_string(valorInvestido) + "," +
             to_string(qtdAssinaturas) + "," + to_string(fundoEmergencia) + "," +
             to_string(qtdTransacoes) + "," + tipoRenda + "," + to_string(aluguel) + "," +
             fluxoCaixa + "," + to_string(notaAconselhamento) + "," + to_string(flagFraude);
    return dados;
}

// ------------------------------------------------------------
// verificaNaoNegativo: metodo auxiliar usado pelos sets. Caso
// o valor seja negativo, exibe uma mensagem e usa 0 como
// valor padrao.
// ------------------------------------------------------------
double PerfilFinanceiro::verificaNaoNegativo(double valor, string campo) const {
    if (valor < 0.0) {
        cout << "[ERRO] " << campo << " nao pode ser negativo. Usando 0." << endl;
        return 0.0;
    }
    return valor;
}

// ------------------------------------------------------------
// Metodos get: retornam os valores dos atributos privados.
// ------------------------------------------------------------
int PerfilFinanceiro::getId() const { return id; }
string PerfilFinanceiro::getMesAno() const { return mesAno; }
char PerfilFinanceiro::getTipo() const { return tipo; }

double PerfilFinanceiro::getRenda() const { return renda; }
double PerfilFinanceiro::getScore() const { return score; }
string PerfilFinanceiro::getTipoRenda() const { return tipoRenda; }
string PerfilFinanceiro::getNivelEstresse() const { return nivelEstresse; }
string PerfilFinanceiro::getCategoria() const { return categoria; }

double PerfilFinanceiro::getGastoTotal() const { return gastoTotal; }
double PerfilFinanceiro::getTaxaEndividamento() const { return taxaEndividamento; }
double PerfilFinanceiro::getPagamentoEmprestimo() const { return pagamentoEmprestimo; }
double PerfilFinanceiro::getAluguel() const { return aluguel; }

double PerfilFinanceiro::getValorInvestido() const { return valorInvestido; }
double PerfilFinanceiro::getFundoEmergencia() const { return fundoEmergencia; }
int PerfilFinanceiro::getQtdAssinaturas() const { return qtdAssinaturas; }
int PerfilFinanceiro::getQtdTransacoes() const { return qtdTransacoes; }
double PerfilFinanceiro::getTaxaPoupanca() const { return taxaPoupanca; }
double PerfilFinanceiro::getMetaOrcamento() const { return metaOrcamento; }
string PerfilFinanceiro::getCenarioEconomico() const { return cenarioEconomico; }
string PerfilFinanceiro::getFluxoCaixa() const { return fluxoCaixa; }
double PerfilFinanceiro::getNotaAconselhamento() const { return notaAconselhamento; }
int PerfilFinanceiro::getFlagFraude() const { return flagFraude; }

// ------------------------------------------------------------
// Metodos set: atualizam os atributos privados. Valores fora
// do intervalo valido sao substituidos por um valor padrao.
// ------------------------------------------------------------
void PerfilFinanceiro::setId(int novoId) { id = novoId; }
void PerfilFinanceiro::setMesAno(string novoMesAno) { mesAno = novoMesAno; }

void PerfilFinanceiro::setTipo(char novoTipo) {
    tipo = (novoTipo == 'D') ? 'D' : 'S';    // Qualquer valor diferente de 'D' vira 'S'.
}

void PerfilFinanceiro::setRenda(double valor) { renda = verificaNaoNegativo(valor, "Renda"); }

void PerfilFinanceiro::setScore(double valor) {
    if (valor < 0.0 || valor > 1000.0) {
        cout << "[ERRO] Score deve estar entre 0 e 1000. Usando 0." << endl;
        valor = 0.0;
    }
    score = valor;
}

void PerfilFinanceiro::setTipoRenda(string valor) { tipoRenda = valor; }
void PerfilFinanceiro::setNivelEstresse(string valor) { nivelEstresse = valor; }
void PerfilFinanceiro::setCategoria(string valor) { categoria = valor; }

void PerfilFinanceiro::setGastoTotal(double valor) { gastoTotal = verificaNaoNegativo(valor, "Gasto total"); }
void PerfilFinanceiro::setTaxaEndividamento(double valor) { taxaEndividamento = verificaNaoNegativo(valor, "Taxa de endividamento"); }
void PerfilFinanceiro::setPagamentoEmprestimo(double valor) { pagamentoEmprestimo = verificaNaoNegativo(valor, "Pagamento de emprestimo"); }
void PerfilFinanceiro::setAluguel(double valor) { aluguel = verificaNaoNegativo(valor, "Aluguel"); }

void PerfilFinanceiro::setValorInvestido(double valor) { valorInvestido = verificaNaoNegativo(valor, "Valor investido"); }
void PerfilFinanceiro::setFundoEmergencia(double valor) { fundoEmergencia = verificaNaoNegativo(valor, "Fundo de emergencia"); }

void PerfilFinanceiro::setQtdAssinaturas(int valor) {
    qtdAssinaturas = (int) verificaNaoNegativo(valor, "Quantidade de assinaturas");
}

void PerfilFinanceiro::setQtdTransacoes(int valor) {
    qtdTransacoes = (int) verificaNaoNegativo(valor, "Quantidade de transacoes");
}

void PerfilFinanceiro::setTaxaPoupanca(double valor) { taxaPoupanca = verificaNaoNegativo(valor, "Taxa de poupanca"); }
void PerfilFinanceiro::setMetaOrcamento(double valor) { metaOrcamento = verificaNaoNegativo(valor, "Meta de orcamento"); }
void PerfilFinanceiro::setCenarioEconomico(string valor) { cenarioEconomico = valor; }
void PerfilFinanceiro::setFluxoCaixa(string valor) { fluxoCaixa = valor; }

void PerfilFinanceiro::setNotaAconselhamento(double valor) {
    if (valor < 0.0 || valor > 100.0) {
        cout << "[ERRO] Nota de aconselhamento deve estar entre 0 e 100. Usando 50." << endl;
        valor = 50.0;
    }
    notaAconselhamento = valor;
}

void PerfilFinanceiro::setFlagFraude(int valor) {
    flagFraude = (valor == 1) ? 1 : 0;       // Apenas 0 ou 1 sao aceitos.
}
