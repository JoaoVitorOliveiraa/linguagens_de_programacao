// ============================================================
// Arquivo: main.cpp
// Descricao: Programa principal. Mostra o menu, le e valida
//            as entradas, usa o GerenciadorFinanceiro para o
//            banco e o MotorPython para a previsao.
// ============================================================

#include "motor_python.h"        // Python.h vem primeiro.
#include <iostream>
#include <iomanip>
#include <string>
#include <vector>
#include <cctype>
#ifdef _WIN32
#include <direct.h>              // _chdir
#include <windows.h>             // Console em UTF-8 e com cores ANSI
#else
#include <unistd.h>              // chdir
#endif
#include "gerenciador_financeiro.h"
#include "perfil_financeiro.h"
#include "python_exception.h"

/* Programa do Projeto Final de Linguagens de Programacao:
   Sistema de Analise Financeira Empresarial com Modelagem
   Estatistica e Preditiva (C++ + SQLite + Python).
   Autores: Joao Vitor dos Santos Oliveira e Jimmy Ricardo Mo Ng */

using namespace std;

// Arquivo do banco SQLite.
const string NOME_BANCO = "financas.db";

const int OPCAO_SAIR = 6;

// Valores aceitos pelo modelo (os mesmos do dataset).
const vector <string> CATEGORIAS = {"Rent", "Groceries", "Utilities", "Transportation", "Healthcare",
                                    "Insurance", "Education", "Entertainment", "Dining Out", "Investments"};
const vector <string> NIVEIS_ESTRESSE = {"Low", "Medium", "High"};
const vector <string> TIPOS_RENDA = {"Salary", "Freelance", "Mixed"};
const vector <string> CENARIOS = {"normal", "inflation", "recession"};
const vector <string> FLUXOS_CAIXA = {"Positive", "Negative", "Neutral"};

// Paleta de cores (codigos ANSI de 256 cores).
#define RESET       "\033[0m"
#define NEGRITO     "\033[1m"
#define AZUL_TITULO "\033[38;5;39m"
#define CIANO       "\033[38;5;51m"
#define VERDE       "\033[38;5;41m"
#define VERMELHO    "\033[38;5;203m"
#define CINZA_TEXTO "\033[38;5;250m"

// ------------------------------------------------------------
// Funcao auxiliar preparaConsole: no Windows, liga o UTF-8 (para
// o titulo em blocos) e as cores ANSI no console do PowerShell/cmd.
// No Linux e no terminal do MSYS2 isso ja funciona sem ajuste.
// ------------------------------------------------------------
void preparaConsole() {
    #ifdef _WIN32
        SetConsoleOutputCP(CP_UTF8);
        HANDLE saida = GetStdHandle(STD_OUTPUT_HANDLE);
        DWORD modo = 0;
        if (saida != INVALID_HANDLE_VALUE && GetConsoleMode(saida, &modo)) {
            SetConsoleMode(saida, modo | 0x0004);   // ENABLE_VIRTUAL_TERMINAL_PROCESSING
        }
    #endif
}

// ------------------------------------------------------------
// Funcao auxiliar exibeCabecalho: titulo em blocos, em azul,
// mostrado uma vez ao iniciar o programa.
// ------------------------------------------------------------
void exibeCabecalho() {
    cout << "\n";
    cout << AZUL_TITULO << "  ███████╗██╗███████╗██████╗█████╗███╗   ███╗ █████╗    █████╗ ███╗   ██╗ █████╗ ██╗   ██╗███████╗█████╗  █████╗██╗███╗   ██╗ █████╗ ███╗   ██╗ █████╗█████╗██╗██████╗  █████╗ \n";
    cout << AZUL_TITULO << "  ██╔════╝██║██╔════╝╚═██╔═╝██╔══╝████╗ ████║██╔══██╗  ██╔══██╗████╗  ██║██╔══██╗██║   ██║██╔════╝██╔══╝  ██╔══╝██║████╗  ██║██╔══██╗████╗  ██║██╔═══╝██╔══╝██║██╔══██╗██╔══██╗\n";
    cout << AZUL_TITULO << "  ███████╗██║███████╗  ██║  ████╗ ██╔████╔██║███████║  ███████║██╔██╗ ██║███████║██║   ██║███████╗████╗   ████╗ ██║██╔██╗ ██║███████║██╔██╗ ██║██║    ████╗ ██║██████╔╝███████║\n";
    cout << AZUL_TITULO << "  ╚════██║██║╚════██║  ██║  ██╔══╝██║╚██╔╝██║██╔══██║  ██╔══██║██║╚██╗██║██╔══██║██║   ██║╚════██║██╔══╝  ██╔══╝██║██║╚██╗██║██╔══██║██║╚██╗██║██║    ██╔══╝██║██╔══██╗██╔══██║\n";
    cout << AZUL_TITULO << "  ███████║██║███████║  ██║  █████╗██║ ╚═╝ ██║██║  ██║  ██║  ██║██║ ╚████║██║  ██║█████╗██║███████║█████╗  ██║   ██║██║ ╚████║██║  ██║██║ ╚████║╚█████╗█████╗██║██║  ██║██║  ██║\n";
    cout << AZUL_TITULO << "  ╚══════╝╚═╝╚══════╝  ╚═╝  ╚════╝╚═╝     ╚═╝╚═╝  ╚═╝  ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝  ╚═╝╚════╝╚═╝╚══════╝╚════╝  ╚═╝   ╚═╝╚═╝  ╚═══╝╚═╝  ╚═╝╚═╝  ╚═══╝ ╚════╝╚════╝╚═╝╚═╝  ╚═╝╚═╝  ╚═╝\n\n" << RESET;
}

// ------------------------------------------------------------
// Funcao auxiliar exibeMenu: opcoes coloridas do menu principal.
// ------------------------------------------------------------
void exibeMenu() {
    cout << "\n";
    cout << "  " << CIANO << ">" << RESET << "  " << CIANO << NEGRITO << "[ 1 ]" << RESET << CIANO << "  Cadastrar Perfil (Simplificado)" << RESET << "\n";
    cout << "  " << CIANO << ">" << RESET << "  " << CIANO << NEGRITO << "[ 2 ]" << RESET << CIANO << "  Cadastrar Perfil (Detalhado)" << RESET << "\n";
    cout << "  " << CIANO << ">" << RESET << "  " << CIANO << NEGRITO << "[ 3 ]" << RESET << CIANO << "  Listar Perfis Cadastrados" << RESET << "\n";
    cout << "  " << CIANO << ">" << RESET << "  " << CIANO << NEGRITO << "[ 4 ]" << RESET << CIANO << "  Excluir Perfil" << RESET << "\n";
    cout << "  " << VERDE << ">" << RESET << "  " << VERDE << NEGRITO << "[ 5 ]" << RESET << VERDE << "  Previsao e Comparacao (Python + ML)" << RESET << "\n";
    cout << "  " << VERMELHO << ">" << RESET << "  " << VERMELHO << NEGRITO << "[ 6 ]" << RESET << VERMELHO << "  Sair do Sistema" << RESET << "\n\n";
}

// ------------------------------------------------------------
// Funcao auxiliar vaiParaPastaDoPrograma: muda o diretorio atual
// para a pasta do executavel (onde estao o .py, os .pkl e o
// banco), para o programa funcionar chamado de qualquer pasta.
// ------------------------------------------------------------
void vaiParaPastaDoPrograma(const char *caminhoExecutavel) {
    string caminho = caminhoExecutavel;
    size_t barra = caminho.find_last_of("/\\");
    if (barra == string::npos) {
        return;                  // Ja esta na pasta do programa.
    }
    string pasta = caminho.substr(0, barra);
    #ifdef _WIN32
        _chdir(pasta.c_str());
    #else
        if (chdir(pasta.c_str()) != 0) {
            cout << "[ERRO] Nao foi possivel acessar a pasta " << pasta << endl;
        }
    #endif
}

// ------------------------------------------------------------
// Funcao auxiliar limparBuffer: limpa o erro do cin e o
// que sobrou no buffer.
// ------------------------------------------------------------
void limparBuffer() {
    cin.clear();
    cin.ignore(1000, '\n');
}

// ------------------------------------------------------------
// Funcao auxiliar lerInteiro: le um inteiro entre minimo e
// maximo, repetindo se a entrada for invalida.
// ------------------------------------------------------------
int lerInteiro(const string &mensagem, int minimo, int maximo) {
    int valor;
    while (true) {
        cout << CINZA_TEXTO << "  " << mensagem << RESET;
        if (cin >> valor && valor >= minimo && valor <= maximo) {
            cin.ignore(1000, '\n');
            return valor;
        }
        cout << VERMELHO << "  [!] Entrada invalida. Digite um numero inteiro entre "
             << minimo << " e " << maximo << "." << RESET << endl;
        limparBuffer();
    }
}

// ------------------------------------------------------------
// Funcao auxiliar lerDouble: le um numero real entre minimo
// e maximo, repetindo se a entrada for invalida.
// ------------------------------------------------------------
double lerDouble(const string &mensagem, double minimo, double maximo) {
    double valor;
    while (true) {
        cout << CINZA_TEXTO << "  " << mensagem << RESET;
        if (cin >> valor && valor >= minimo && valor <= maximo) {
            cin.ignore(1000, '\n');
            return valor;
        }
        cout << VERMELHO << "  [!] Entrada invalida. Digite um numero entre "
             << minimo << " e " << maximo << "." << RESET << endl;
        limparBuffer();
    }
}

// ------------------------------------------------------------
// Funcao auxiliar lerMesAno: le a data como MM/AAAA (aceita
// M/AAAA) e retorna sempre com dois digitos no mes.
// ------------------------------------------------------------
string lerMesAno(const string &mensagem) {
    while (true) {
        string texto;
        cout << CINZA_TEXTO << "  " << mensagem << RESET;
        getline(cin, texto);

        size_t barra = texto.find('/');
        bool valido = (barra == 1 || barra == 2) && (texto.length() == barra + 5);
        for (unsigned i = 0; valido && i < texto.length(); i++) {
            if (i != barra && !isdigit((unsigned char) texto[i])) valido = false;
        }

        if (valido) {
            int mes = stoi(texto.substr(0, barra));
            int ano = stoi(texto.substr(barra + 1));
            if (mes >= 1 && mes <= 12 && ano >= 1900 && ano <= 2100) {
                return ((mes < 10) ? "0" : "") + to_string(mes) + "/" + to_string(ano);
            }
        }
        cout << VERMELHO << "  [!] Data invalida. Use o formato MM/AAAA (ex: 10/2026)." << RESET << endl;
    }
}

// ------------------------------------------------------------
// Funcao auxiliar escolheOpcao: mostra as opcoes numeradas e
// retorna a escolhida.
// ------------------------------------------------------------
string escolheOpcao(const string &titulo, const vector <string> &opcoes) {
    cout << CINZA_TEXTO << "  " << titulo << RESET << endl;
    for (unsigned i = 0; i < opcoes.size(); i++) {
        cout << CINZA_TEXTO << "    [" << (i + 1) << "] " << opcoes[i] << RESET << endl;
    }
    int escolha = lerInteiro("Escolha: ", 1, (int) opcoes.size());
    return opcoes[escolha - 1];
}

// ------------------------------------------------------------
// Funcao auxiliar lePerfilSimplificado: le mes/ano e os 5
// dados principais.
// ------------------------------------------------------------
PerfilFinanceiro lePerfilSimplificado() {
    PerfilFinanceiro perfil;
    perfil.setTipo('S');

    cout << "\n  " << CIANO << "--- CADASTRO DE PERFIL (SIMPLIFICADO) ---" << RESET << endl;
    perfil.setMesAno(lerMesAno("Mes/Ano de referencia (MM/AAAA): "));
    perfil.setRenda(lerDouble("Renda mensal (R$): ", 0.0, 1e9));
    perfil.setGastoTotal(lerDouble("Gasto total do mes (R$): ", 0.0, 1e9));
    perfil.setScore(lerDouble("Score de credito (0 a 1000): ", 0.0, 1000.0));
    perfil.setCategoria(escolheOpcao("Categoria principal de gasto:", CATEGORIAS));
    perfil.setNivelEstresse(escolheOpcao("Nivel de estresse financeiro:", NIVEIS_ESTRESSE));
    return perfil;
}

// ------------------------------------------------------------
// Funcao auxiliar lePerfilDetalhado: le mes/ano e as 19
// entradas, em tres blocos.
// ------------------------------------------------------------
PerfilFinanceiro lePerfilDetalhado() {
    PerfilFinanceiro perfil;
    perfil.setTipo('D');

    cout << "\n  " << CIANO << "--- CADASTRO DE PERFIL (DETALHADO) ---" << RESET << endl;
    perfil.setMesAno(lerMesAno("Mes/Ano de referencia (MM/AAAA): "));

    cout << "\n  " << AZUL_TITULO << "[Bloco 1: Perfil do Cliente]" << RESET << endl;
    perfil.setRenda(lerDouble("Renda mensal (R$): ", 0.0, 1e9));
    perfil.setScore(lerDouble("Score de credito (0 a 1000): ", 0.0, 1000.0));
    perfil.setTipoRenda(escolheOpcao("Tipo de renda:", TIPOS_RENDA));
    perfil.setNivelEstresse(escolheOpcao("Nivel de estresse financeiro:", NIVEIS_ESTRESSE));
    perfil.setCategoria(escolheOpcao("Categoria principal de gasto:", CATEGORIAS));

    cout << "\n  " << AZUL_TITULO << "[Bloco 2: Dividas e Custos Fixos]" << RESET << endl;
    perfil.setGastoTotal(lerDouble("Gasto total do mes (R$): ", 0.0, 1e9));
    perfil.setTaxaEndividamento(lerDouble("Taxa de endividamento (ex: 0.30 para 30%): ", 0.0, 1.0));
    perfil.setPagamentoEmprestimo(lerDouble("Pagamento mensal de emprestimos (R$): ", 0.0, 1e9));
    perfil.setAluguel(lerDouble("Aluguel ou financiamento imobiliario (R$): ", 0.0, 1e9));

    cout << "\n  " << AZUL_TITULO << "[Bloco 3: Comportamento Financeiro]" << RESET << endl;
    perfil.setValorInvestido(lerDouble("Valor investido no mes (R$): ", 0.0, 1e9));
    perfil.setFundoEmergencia(lerDouble("Fundo de emergencia (R$): ", 0.0, 1e9));
    perfil.setQtdAssinaturas(lerInteiro("Quantidade de assinaturas ativas: ", 0, 1000));
    perfil.setQtdTransacoes(lerInteiro("Quantidade de transacoes no mes: ", 0, 100000));
    perfil.setTaxaPoupanca(lerDouble("Taxa de poupanca (ex: 0.10 para 10%): ", 0.0, 1.0));
    perfil.setMetaOrcamento(lerDouble("Meta de orcamento mensal (R$): ", 0.0, 1e9));
    perfil.setCenarioEconomico(escolheOpcao("Cenario economico:", CENARIOS));
    perfil.setFluxoCaixa(escolheOpcao("Status do fluxo de caixa:", FLUXOS_CAIXA));
    perfil.setNotaAconselhamento(lerDouble("Nota de aconselhamento financeiro (0 a 100): ", 0.0, 100.0));
    perfil.setFlagFraude(lerInteiro("Houve suspeita de fraude no mes? (0 - Nao | 1 - Sim): ", 0, 1));
    return perfil;
}

// ------------------------------------------------------------
// Funcao auxiliar imprimePerfis: mostra os perfis em tabela.
// ------------------------------------------------------------
void imprimePerfis(const vector <PerfilFinanceiro> &perfis) {
    if (perfis.empty()) {
        cout << "\n" << VERMELHO << "  [!] Nenhum perfil cadastrado." << RESET << endl;
        return;
    }

    cout << "\n  " << CIANO << "--- LISTA DE PERFIS CADASTRADOS ---" << RESET << endl;
    cout << NEGRITO << left
         << setw(5) << "ID" << setw(9) << "Mes/Ano" << setw(6) << "Tipo"
         << setw(13) << "Renda (R$)" << setw(13) << "Gasto (R$)" << setw(8) << "Score"
         << setw(16) << "Categoria" << "Estresse" << RESET << endl;
    cout << string(78, '-') << endl;

    cout << fixed << setprecision(2);
    for (unsigned i = 0; i < perfis.size(); i++) {
        cout << setw(5) << perfis[i].getId()
             << setw(9) << perfis[i].getMesAno()
             << setw(6) << perfis[i].getTipo()
             << setw(13) << perfis[i].getRenda()
             << setw(13) << perfis[i].getGastoTotal()
             << setw(8) << setprecision(0) << perfis[i].getScore() << setprecision(2)
             << setw(16) << perfis[i].getCategoria()
             << perfis[i].getNivelEstresse() << endl;
    }
    cout << string(78, '-') << endl;
    cout << CINZA_TEXTO << "Tipo: S = simplificado | D = detalhado" << RESET << endl;
}

int main(int argc, char *argv[]) {
    if (argc > 0) vaiParaPastaDoPrograma(argv[0]);

    preparaConsole();

    GerenciadorFinanceiro gerenciador(NOME_BANCO);
    MotorPython motor;
    int opcao;

    exibeCabecalho();

    // Menu repete ate a opcao Sair.
    do {
        exibeMenu();
        opcao = lerInteiro("Escolha uma opcao: ", 1, OPCAO_SAIR);

        // -----------------------------------------------------
        // Opcoes 1 e 2: Cadastro
        // -----------------------------------------------------
        if (opcao == 1 || opcao == 2) {
            PerfilFinanceiro perfil = (opcao == 1) ? lePerfilSimplificado() : lePerfilDetalhado();

            if (gerenciador.inserePerfil(perfil)) {
                cout << VERDE << "\n  [OK] Perfil cadastrado com sucesso!" << RESET << endl;
            } else {
                cout << VERMELHO << "\n  [!] Nao foi possivel salvar o perfil no banco." << RESET << endl;
            }
        }

        // -----------------------------------------------------
        // Opcao 3: Listar perfis
        // -----------------------------------------------------
        else if (opcao == 3) {
            imprimePerfis(gerenciador.buscaPerfis());
        }

        // -----------------------------------------------------
        // Opcao 4: Excluir perfil
        // -----------------------------------------------------
        else if (opcao == 4) {
            int id = lerInteiro("ID do perfil a excluir: ", 1, 2147483647);

            if (gerenciador.excluiPerfil(id)) {
                cout << VERDE << "\n  [OK] Perfil " << id << " excluido com sucesso!" << RESET << endl;
            } else {
                cout << VERMELHO << "\n  [!] Perfil " << id << " nao encontrado." << RESET << endl;
            }
        }

        // -----------------------------------------------------
        // Opcao 5: Previsao (Python)
        // -----------------------------------------------------
        else if (opcao == 5) {
            int id = lerInteiro("ID do perfil para a previsao: ", 1, 2147483647);
            string dados;

            if (!gerenciador.buscaDadosPrevisao(id, dados)) {
                cout << VERMELHO << "\n  [!] Perfil " << id << " nao encontrado." << RESET << endl;
                continue;
            }

            cout << CINZA_TEXTO << "  Calculando previsao no Python..." << RESET << endl;
            try {
                cout << "\n" << motor.prever(dados) << endl;
            } catch (PythonException &except) {
                cout << VERMELHO << except.what() << RESET << endl;
            }
        }

    } while (opcao != OPCAO_SAIR);

    cout << "\n  " << CIANO << "Encerrando o Sistema de Analise Financeira Empresarial..." << RESET << "\n" << endl;

    return 0;
}
