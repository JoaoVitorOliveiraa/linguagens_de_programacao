// ============================================================
// Arquivo: main.cpp
// Descricao: Programa principal do Sistema de Analise Financeira
//            Empresarial. Gerencia o menu interativo, valida as
//            entradas do analista financeiro e integra C++,
//            SQLite e Python de forma segura.
// ============================================================

#include <iostream>
#include <string>
#include <limits>
#include <vector>
#include <iomanip>
#include <cctype>

#ifdef _WIN32
#include <windows.h>
#endif

#include "gerenciador_financeiro.h"
#include "perfil_financeiro.h"

using namespace std;

// =====================================================================
// PALETA DE CORES (ANSI)
// =====================================================================
#define RESET       "\033[0m"
#define NEGRITO     "\033[1m"
#define AZUL_TITULO "\033[38;5;39m"
#define CIANO       "\033[38;5;51m"
#define VERDE       "\033[38;5;41m"
#define VERMELHO    "\033[38;5;203m"
#define CINZA_TEXTO "\033[38;5;250m"

// Limpa o estado de erro do fluxo cin e descarta residuos no buffer.
void limparBuffer() {
    cin.clear();
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
}

// Le um numero real (double) com validacao contra entradas nao numericas
// e contra valores fora do intervalo [minimo, maximo].
double lerDouble(string mensagem, double minimo = 0.0,
                 double maximo = numeric_limits<double>::max()) {
    double valor;
    while (true) {
        cout << CINZA_TEXTO << "  " << mensagem << RESET;
        if (cin >> valor && valor >= minimo && valor <= maximo) {
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            return valor;
        } else {
            cout << VERMELHO << "  [!] Entrada invalida. Digite um numero >= " << minimo;
            if (maximo < numeric_limits<double>::max()) {
                cout << " e <= " << maximo;
            }
            cout << ".\n" << RESET;
            limparBuffer();
        }
    }
}

// Le um numero inteiro com validacao contra letras ou valores fora do
// intervalo [minimo, maximo].
int lerInteiro(string mensagem, int minimo = 0, int maximo = numeric_limits<int>::max()) {
    int valor;
    while (true) {
        cout << CINZA_TEXTO << "  " << mensagem << RESET;
        if (cin >> valor && valor >= minimo && valor <= maximo) {
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            return valor;
        } else {
            cout << VERMELHO << "  [!] Entrada invalida. Digite um numero inteiro >= " << minimo;
            if (maximo < numeric_limits<int>::max()) {
                cout << " e <= " << maximo;
            }
            cout << ".\n" << RESET;
            limparBuffer();
        }
    }
}

// Le uma string nao vazia.
string lerTextoNaoVazio(string mensagem) {
    string texto;
    while (true) {
        cout << CINZA_TEXTO << "  " << mensagem << RESET;
        getline(cin, texto);
        if (!texto.empty()) {
            return texto;
        }
        cout << VERMELHO << "  [!] Este campo nao pode ficar vazio.\n" << RESET;
    }
}

// Le o mes/ano de referencia no formato MM/AAAA (aceita tambem M/AAAA)
// e devolve sempre normalizado como MM/AAAA, para que o historico possa
// ser ordenado cronologicamente no SQLite.
string lerMesAno(string mensagem) {
    while (true) {
        string texto = lerTextoNaoVazio(mensagem);
        size_t barra = texto.find('/');
        bool formatoOk = (barra == 1 || barra == 2) && texto.size() - barra - 1 == 4;
        for (size_t i = 0; formatoOk && i < texto.size(); i++) {
            if (i != barra && !isdigit((unsigned char)texto[i])) {
                formatoOk = false;
            }
        }
        if (formatoOk) {
            int mes = stoi(texto.substr(0, barra));
            int ano = stoi(texto.substr(barra + 1));
            if (mes >= 1 && mes <= 12 && ano >= 1900 && ano <= 2100) {
                return (mes < 10 ? "0" : "") + to_string(mes) + "/" + to_string(ano);
            }
        }
        cout << VERMELHO << "  [!] Data invalida. Use o formato MM/AAAA (ex: 10/2026).\n" << RESET;
    }
}

// Seleciona uma opcao categorica valida para evitar erro nos encoders do Python.
string escolherOpcaoCategorica(string titulo, const vector<string>& opcoes) {
    cout << CINZA_TEXTO << "  " << titulo << "\n" << RESET;
    for (unsigned i = 0; i < opcoes.size(); i++) {
        cout << CINZA_TEXTO << "    [" << (i + 1) << "] " << opcoes[i] << "\n" << RESET;
    }
    while (true) {
        int escolha = lerInteiro("Escolha uma opcao (1 a " + to_string(opcoes.size()) + "): ", 1);
        if (escolha >= 1 && escolha <= (int)opcoes.size()) {
            return opcoes[escolha - 1];
        }
        cout << VERMELHO << "  [!] Opcao fora do intervalo permitido.\n" << RESET;
    }
}

// Exibe o cabecalho ASCII apenas na inicializacao do sistema.
void exibirCabecalho() {
    cout << "\n";
    cout << AZUL_TITULO << "  ███████╗██╗███████╗██████╗█████╗███╗   ███╗ █████╗    █████╗ ███╗   ██╗ █████╗ ██╗   ██╗███████╗█████╗  █████╗██╗███╗   ██╗ █████╗ ███╗   ██╗ █████╗█████╗██╗██████╗  █████╗ \n";
    cout << AZUL_TITULO << "  ██╔════╝██║██╔════╝╚═██╔═╝██╔══╝████╗ ████║██╔══██╗  ██╔══██╗████╗  ██║██╔══██╗██║   ██║██╔════╝██╔══╝  ██╔══╝██║████╗  ██║██╔══██╗████╗  ██║██╔═══╝██╔══╝██║██╔══██╗██╔══██╗\n";
    cout << AZUL_TITULO << "  ███████╗██║███████╗  ██║  ████╗ ██╔████╔██║███████║  ███████║██╔██╗ ██║███████║██║   ██║███████╗████╗   ████╗ ██║██╔██╗ ██║███████║██╔██╗ ██║██║    ████╗ ██║██████╔╝███████║\n";
    cout << AZUL_TITULO << "  ╚════██║██║╚════██║  ██║  ██╔══╝██║╚██╔╝██║██╔══██║  ██╔══██║██║╚██╗██║██╔══██║██║   ██║╚════██║██╔══╝  ██╔══╝██║██║╚██╗██║██╔══██║██║╚██╗██║██║    ██╔══╝██║██╔══██╗██╔══██║\n";
    cout << AZUL_TITULO << "  ███████║██║███████║  ██║  █████╗██║ ╚═╝ ██║██║  ██║  ██║  ██║██║ ╚████║██║  ██║█████╗██║███████║█████╗  ██║   ██║██║ ╚████║██║  ██║██║ ╚████║╚█████╗█████╗██║██║  ██║██║  ██║\n";
    cout << AZUL_TITULO << "  ╚══════╝╚═╝╚══════╝  ╚═╝  ╚════╝╚═╝     ╚═╝╚═╝  ╚═╝  ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝  ╚═╝╚════╝╚═╝╚══════╝╚════╝  ╚═╝   ╚═╝╚═╝  ╚═══╝╚═╝  ╚═╝╚═╝  ╚═══╝ ╚════╝╚════╝╚═╝╚═╝  ╚═╝╚═╝  ╚═╝\n\n" << RESET;
}

// Exibe o menu interativo principal.
void exibirOpcoes() {
    cout << "\n";
    cout << "  " << CIANO << ">" << RESET << "  " << CIANO << NEGRITO << "[ 1 ]" << RESET << CIANO << "  Cadastrar Perfil (Simplificado)" << RESET << "\n";
    cout << "  " << CIANO << ">" << RESET << "  " << CIANO << NEGRITO << "[ 2 ]" << RESET << CIANO << "  Cadastrar Perfil (Detalhado)" << RESET << "\n";
    cout << "  " << CIANO << ">" << RESET << "  " << CIANO << NEGRITO << "[ 3 ]" << RESET << CIANO << "  Listar Perfis Cadastrados" << RESET << "\n";
    cout << "  " << CIANO << ">" << RESET << "  " << CIANO << NEGRITO << "[ 4 ]" << RESET << CIANO << "  Excluir Perfil" << RESET << "\n";
    cout << "  " << VERDE << ">" << RESET << "  " << VERDE << NEGRITO << "[ 5 ]" << RESET << VERDE << "  Previsao e Comparacao (Python + ML)" << RESET << "\n";
    cout << "  " << VERMELHO << ">" << RESET << "  " << VERMELHO << NEGRITO << "[ 6 ]" << RESET << VERMELHO << "  Sair do Sistema" << RESET << "\n\n";
}

int main() {
    #ifdef _WIN32
        SetConsoleOutputCP(CP_UTF8);
        _putenv("PYTHONHOME=C:/msys64/ucrt64");
        _putenv("PYTHONPATH=C:/msys64/ucrt64/lib/python3.10;C:/msys64/ucrt64/lib/python3.10/site-packages");
    #endif

    // Inicializa o interpretador Python embutido (uma unica vez).
    Py_Initialize();
    if (!Py_IsInitialized()) {
        cerr << VERMELHO << "  [!] Falha ao inicializar o interpretador Python.\n" << RESET;
        return 1;
    }

    GerenciadorFinanceiro gerenciador("financas.db");
    int opcao;

    // Listas controladas de categorias validas no modelo treinado.
    // (mesmos valores do personal_finance_tracker_dataset.csv usado no treino)
    vector<string> categoriasValidas = {"Rent", "Groceries", "Utilities", "Transportation", "Healthcare",
                                        "Insurance", "Education", "Entertainment", "Dining Out", "Investments"};
    vector<string> estressesValidos = {"Low", "Medium", "High"};
    vector<string> tiposRendaValidos = {"Salary", "Freelance", "Mixed"};
    vector<string> cenariosValidos = {"normal", "inflation", "recession"};
    vector<string> fluxosValidos = {"Positive", "Negative", "Neutral"};

    exibirCabecalho();

    do {
        exibirOpcoes();
        opcao = lerInteiro("Escolha uma opcao: ", 1, 6);

        // -----------------------------------------------------
        // Opcao 1: Cadastro Simplificado (5 entradas principais)
        // -----------------------------------------------------
        if (opcao == 1) {
            PerfilFinanceiro novoPerfil;
            novoPerfil.setTipo("S");

            cout << "\n  " << CIANO << "--- CADASTRO HISTORICO (SIMPLIFICADO) ---\n" << RESET;
            novoPerfil.setMesAno(lerMesAno("Mes/Ano de Referencia (ex: 10/2026): "));
            novoPerfil.setRenda(lerDouble("Renda Mensal (R$): ", 0.0));
            novoPerfil.setGastoTotal(lerDouble("Gasto Total do Mes Passado (R$): ", 0.0));
            novoPerfil.setScore(lerDouble("Score de Credito (0 a 1000): ", 0.0, 1000.0));
            novoPerfil.setCategoriaPrincipal(escolherOpcaoCategorica("Categoria Principal:", categoriasValidas));
            novoPerfil.setNivelEstresse(escolherOpcaoCategorica("Nivel de Estresse Financeiro:", estressesValidos));

            if (gerenciador.inserirPerfil(novoPerfil)) {
                cout << VERDE << "\n  [OK] Perfil simplificado cadastrado com sucesso!\n" << RESET;
            } else {
                cout << VERMELHO << "\n  [!] Erro ao salvar perfil no banco de dados.\n" << RESET;
            }
        }

        // -----------------------------------------------------
        // Opcao 2: Cadastro Detalhado (todas as 19 features)
        // -----------------------------------------------------
        else if (opcao == 2) {
            PerfilFinanceiro novoPerfil;
            novoPerfil.setTipo("D");

            cout << "\n  " << CIANO << "--- CADASTRO DETALHADO (TODAS AS FEATURES) ---\n" << RESET;
            novoPerfil.setMesAno(lerMesAno("Mes/Ano de Referencia (ex: 10/2026): "));

            cout << "\n  " << AZUL_TITULO << "[Bloco 1: Perfil do Cliente]" << RESET << "\n";
            novoPerfil.setRenda(lerDouble("Renda Mensal (R$): ", 0.0));
            novoPerfil.setScore(lerDouble("Score de Credito (0 a 1000): ", 0.0, 1000.0));
            novoPerfil.setIncomeType(escolherOpcaoCategorica("Tipo de Renda:", tiposRendaValidos));
            novoPerfil.setNivelEstresse(escolherOpcaoCategorica("Nivel de Estresse Financeiro:", estressesValidos));
            novoPerfil.setCategoriaPrincipal(escolherOpcaoCategorica("Categoria Principal:", categoriasValidas));

            cout << "\n  " << AZUL_TITULO << "[Bloco 2: Dividas e Custos Fixos]" << RESET << "\n";
            novoPerfil.setGastoTotal(lerDouble("Gasto Total do Mes Passado (R$): ", 0.0));
            novoPerfil.setDebtToIncomeRatio(lerDouble("Taxa de Endividamento (ex: 0.30 para 30%): ", 0.0, 1.0));
            novoPerfil.setLoanPayment(lerDouble("Pagamento Mensal de Emprestimo (R$): ", 0.0));
            novoPerfil.setRentOrMortgage(lerDouble("Aluguel ou Financiamento Imobiliario (R$): ", 0.0));

            cout << "\n  " << AZUL_TITULO << "[Bloco 3: Comportamento Financeiro]" << RESET << "\n";
            novoPerfil.setInvestmentAmount(lerDouble("Valor Investido no Mes (R$): ", 0.0));
            novoPerfil.setEmergencyFund(lerDouble("Reserva / Fundo de Emergencia (R$): ", 0.0));
            novoPerfil.setSubscriptionServices(lerInteiro("Quantidade de Assinaturas Ativas: ", 0));
            novoPerfil.setTransactionCount(lerInteiro("Quantidade de Transacoes no Mes: ", 0));
            novoPerfil.setSavingsRate(lerDouble("Taxa de Poupanca (ex: 0.10 para 10%): ", 0.0, 1.0));
            novoPerfil.setBudgetGoal(lerDouble("Meta de Orcamento Mensal (R$): ", 0.0));
            novoPerfil.setFinancialScenario(escolherOpcaoCategorica("Cenario Economico:", cenariosValidos));
            novoPerfil.setCashFlowStatus(escolherOpcaoCategorica("Status do Fluxo de Caixa:", fluxosValidos));

            novoPerfil.setFinancialAdviceScore(lerDouble("Nota de Aconselhamento Financeiro (0 a 100): ", 0.0, 100.0));
            novoPerfil.setFraudFlag(lerInteiro("Houve suspeita de fraude no mes? (0 = Nao, 1 = Sim): ", 0, 1));

            if (gerenciador.inserirPerfil(novoPerfil)) {
                cout << VERDE << "\n  [OK] Perfil detalhado cadastrado com sucesso!\n" << RESET;
            } else {
                cout << VERMELHO << "\n  [!] Erro ao salvar perfil no banco de dados.\n" << RESET;
            }
        }

        // -----------------------------------------------------
        // Opcao 3: Listar Perfis Cadastrados (tabela formatada)
        // -----------------------------------------------------
        else if (opcao == 3) {
            vector<PerfilFinanceiro> perfis = gerenciador.buscarTodosPerfis();

            if (perfis.empty()) {
                cout << "\n" << VERMELHO << "  [!] Nenhum perfil cadastrado no banco de dados.\n" << RESET;
            } else {
                cout << "\n  " << CIANO << "--- LISTA DE PERFIS CADASTRADOS ---\n" << RESET;
                cout << NEGRITO << left
                     << "  " << setw(4) << "ID"
                     << " | " << setw(8) << "Mes/Ano"
                     << " | " << setw(4) << "Tipo"
                     << " | " << setw(12) << "Renda (R$)"
                     << " | " << setw(12) << "Gasto (R$)"
                     << " | " << setw(6) << "Score"
                     << " | " << setw(13) << "Categoria"
                     << " | " << setw(8) << "Estresse" << "\n" << RESET;
                cout << "  ----------------------------------------------------------------------------------------\n";

                cout << fixed << setprecision(2);
                for (unsigned i = 0; i < perfis.size(); i++) {
                    cout << left
                         << "  " << setw(4) << perfis[i].getId()
                         << " | " << setw(8) << perfis[i].getMesAno()
                         << " | " << setw(4) << perfis[i].getTipo()
                         << " | " << setw(12) << perfis[i].getRenda()
                         << " | " << setw(12) << perfis[i].getGastoTotal()
                         << " | " << setw(6) << perfis[i].getScore()
                         << " | " << setw(13) << perfis[i].getCategoriaPrincipal()
                         << " | " << setw(8) << perfis[i].getNivelEstresse() << "\n";
                }
                cout << "  ----------------------------------------------------------------------------------------\n";
            }
        }

        // -----------------------------------------------------
        // Opcao 4: Excluir Perfil por ID
        // -----------------------------------------------------
        else if (opcao == 4) {
            int id = lerInteiro("Digite o ID do perfil para excluir: ", 1);
            if (gerenciador.excluirPerfil(id)) {
                cout << VERDE << "\n  [OK] Perfil ID " << id << " excluido com sucesso!\n" << RESET;
            } else {
                cout << VERMELHO << "\n  [!] Perfil ID " << id << " nao encontrado.\n" << RESET;
            }
        }

        // -----------------------------------------------------
        // Opcao 5: Previsao e Comparacao (Python + ML)
        // -----------------------------------------------------
        else if (opcao == 5) {
            int id = lerInteiro("Digite o ID do perfil para prever: ", 1);
            gerenciador.preverGastosPython(id);
        }

    } while (opcao != 6);

    // Finaliza o interpretador Python antes de encerrar.
    Py_Finalize();

    cout << "\n  " << CIANO << "Encerrando o Sistema de Analise Financeira Empresarial...\n\n" << RESET;
    return 0;
}