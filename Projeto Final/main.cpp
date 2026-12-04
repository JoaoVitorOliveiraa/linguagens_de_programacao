// ============================================================
// Arquivo: main.cpp
// Descricao: Programa principal (menu, leitura das entradas,
//            banco e previsao).
// ============================================================

#include "motor_python.h"        // Python.h vem primeiro.
#include <iostream>
#include <iomanip>
#include <string>
#include <vector>
#include <cctype>
#include <cstdlib>
#include <sstream>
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

// Valores aceitos pelo modelo (em ingles, como no dataset).
const vector <string> CATEGORIAS = {"Rent", "Groceries", "Utilities", "Transportation", "Healthcare",
                                    "Insurance", "Education", "Entertainment", "Dining Out", "Investments"};
const vector <string> NIVEIS_ESTRESSE = {"Low", "Medium", "High"};
const vector <string> TIPOS_RENDA = {"Salary", "Freelance", "Mixed"};
const vector <string> CENARIOS = {"normal", "inflation", "recession"};
const vector <string> FLUXOS_CAIXA = {"Positive", "Negative", "Neutral"};

// Traducoes mostradas na tela, na mesma ordem dos vetores acima.
const vector <string> CATEGORIAS_PT = {"Aluguel", "Supermercado", "Contas Basicas", "Transporte", "Saude",
                                       "Seguros", "Educacao", "Lazer", "Restaurantes", "Investimentos"};
const vector <string> NIVEIS_ESTRESSE_PT = {"Baixo", "Medio", "Alto"};
const vector <string> TIPOS_RENDA_PT = {"Salario", "Autonomo", "Mista"};
const vector <string> CENARIOS_PT = {"Normal", "Inflacao", "Recessao"};
const vector <string> FLUXOS_CAIXA_PT = {"Positivo", "Negativo", "Neutro"};

// Paleta de cores (codigos ANSI de 256 cores).
#define RESET       "\033[0m"
#define NEGRITO     "\033[1m"
#define AZUL_TITULO "\033[38;5;39m"
#define CIANO       "\033[38;5;51m"
#define VERDE       "\033[38;5;41m"
#define VERMELHO    "\033[38;5;203m"
#define CINZA_TEXTO "\033[38;5;250m"
#define ROXO        "\033[38;5;141m"
#define LARANJA     "\033[38;5;208m"

// Cor das perguntas: cinza no menu, roxo nos cadastros.
string corTexto = CINZA_TEXTO;

// ------------------------------------------------------------
// Funcao auxiliar preparaConsole: liga UTF-8 e cores no Windows.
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
// Funcao auxiliar escreveUtf8: escreve texto UTF-8 (WriteConsoleW
// no console do Windows, cout no resto).
// ------------------------------------------------------------
void escreveUtf8(const string &texto) {
    #ifdef _WIN32
        HANDLE saida = GetStdHandle(STD_OUTPUT_HANDLE);
        DWORD modo = 0;
        if (saida != INVALID_HANDLE_VALUE && GetConsoleMode(saida, &modo)) {
            cout.flush();
            int tamanho = MultiByteToWideChar(CP_UTF8, 0, texto.c_str(), (int) texto.size(), NULL, 0);
            if (tamanho > 0) {
                wstring largo(tamanho, L' ');
                MultiByteToWideChar(CP_UTF8, 0, texto.c_str(), (int) texto.size(), &largo[0], tamanho);
                DWORD escritos = 0;
                WriteConsoleW(saida, largo.c_str(), (DWORD) largo.size(), &escritos, NULL);
            }
            return;
        }
    #endif
    cout << texto;
}
// ------------------------------------------------------------
// Funcao auxiliar exibeCabecalho: titulo do programa.
// ------------------------------------------------------------
void exibeCabecalho() {
    ostringstream banner;
    // Desliga a quebra de linha enquanto escreve o titulo (175 colunas).
    banner << "\033[?7l";
    banner << "\n";
    banner << AZUL_TITULO << "  ███████╗██╗███████╗██████╗█████╗███╗   ███╗ █████╗    █████╗ ███╗   ██╗ █████╗ ██╗   ██╗███████╗█████╗  █████╗██╗███╗   ██╗ █████╗ ███╗   ██╗ █████╗█████╗██╗██████╗  █████╗ \n";
    banner << AZUL_TITULO << "  ██╔════╝██║██╔════╝╚═██╔═╝██╔══╝████╗ ████║██╔══██╗  ██╔══██╗████╗  ██║██╔══██╗██║   ██║██╔════╝██╔══╝  ██╔══╝██║████╗  ██║██╔══██╗████╗  ██║██╔═══╝██╔══╝██║██╔══██╗██╔══██╗\n";
    banner << AZUL_TITULO << "  ███████╗██║███████╗  ██║  ████╗ ██╔████╔██║███████║  ███████║██╔██╗ ██║███████║██║   ██║███████╗████╗   ████╗ ██║██╔██╗ ██║███████║██╔██╗ ██║██║    ████╗ ██║██████╔╝███████║\n";
    banner << AZUL_TITULO << "  ╚════██║██║╚════██║  ██║  ██╔══╝██║╚██╔╝██║██╔══██║  ██╔══██║██║╚██╗██║██╔══██║██║   ██║╚════██║██╔══╝  ██╔══╝██║██║╚██╗██║██╔══██║██║╚██╗██║██║    ██╔══╝██║██╔══██╗██╔══██║\n";
    banner << AZUL_TITULO << "  ███████║██║███████║  ██║  █████╗██║ ╚═╝ ██║██║  ██║  ██║  ██║██║ ╚████║██║  ██║█████╗██║███████║█████╗  ██║   ██║██║ ╚████║██║  ██║██║ ╚████║╚█████╗█████╗██║██║  ██║██║  ██║\n";
    banner << AZUL_TITULO << "  ╚══════╝╚═╝╚══════╝  ╚═╝  ╚════╝╚═╝     ╚═╝╚═╝  ╚═╝  ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝  ╚═╝╚════╝╚═╝╚══════╝╚════╝  ╚═╝   ╚═╝╚═╝  ╚═══╝╚═╝  ╚═╝╚═╝  ╚═══╝ ╚════╝╚════╝╚═╝╚═╝  ╚═╝╚═╝  ╚═╝\n\n" << RESET;
    banner << "\033[?7h";
    escreveUtf8(banner.str());
}

// ------------------------------------------------------------
// Funcao auxiliar exibeMenu: opcoes coloridas do menu principal.
// ------------------------------------------------------------
void exibeMenu() {
    cout << "\n";
    cout << "  " << ROXO << ">" << RESET << "  " << ROXO << NEGRITO << "[ 1 ]" << RESET << ROXO << "  Cadastrar Perfil (Simplificado)" << RESET << "\n";
    cout << "  " << ROXO << ">" << RESET << "  " << ROXO << NEGRITO << "[ 2 ]" << RESET << ROXO << "  Cadastrar Perfil (Detalhado)" << RESET << "\n";
    cout << "  " << LARANJA << ">" << RESET << "  " << LARANJA << NEGRITO << "[ 3 ]" << RESET << LARANJA << "  Listar Perfis Cadastrados" << RESET << "\n";
    cout << "  " << CIANO << ">" << RESET << "  " << CIANO << NEGRITO << "[ 4 ]" << RESET << CIANO << "  Excluir Perfil" << RESET << "\n";
    cout << "  " << VERDE << ">" << RESET << "  " << VERDE << NEGRITO << "[ 5 ]" << RESET << VERDE << "  Previsao e Comparacao (Python + ML)" << RESET << "\n";
    cout << "  " << VERMELHO << ">" << RESET << "  " << VERMELHO << NEGRITO << "[ 6 ]" << RESET << VERMELHO << "  Sair do Sistema" << RESET << "\n\n";
}

// ------------------------------------------------------------
// Funcao auxiliar vaiParaPastaDoPrograma: vai para a pasta do
// executavel (onde ficam o .py, os .pkl e o banco).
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
// Funcao auxiliar formataNumero: numero sem notacao cientifica
// (1000000000 -> "1.000.000.000").
// ------------------------------------------------------------
string formataNumero(double valor) {
    ostringstream saida;
    if (valor == (long long) valor) {
        string digitos = to_string((long long) valor);
        int inicio = (digitos[0] == '-') ? 1 : 0;
        for (int i = (int) digitos.length() - 3; i > inicio; i -= 3) {
            digitos.insert(i, ".");
        }
        return digitos;
    }
    saida << fixed << setprecision(2) << valor;
    return saida.str();
}

// ------------------------------------------------------------
// Funcao auxiliar leLinha: le uma linha sem os espacos do fim.
// Se a entrada acabar (Ctrl+D / Ctrl+Z), encerra o programa.
// ------------------------------------------------------------
string leLinha() {
    string linha;
    if (!getline(cin, linha)) {
        cout << "\n" << RESET << endl;
        exit(0);
    }
    while (!linha.empty() && isspace((unsigned char) linha[linha.length() - 1])) {
        linha.erase(linha.length() - 1);
    }
    return linha;
}

// ------------------------------------------------------------
// Funcao auxiliar lerInteiro: le um inteiro entre minimo e maximo.
// ------------------------------------------------------------
int lerInteiro(const string &mensagem, int minimo, int maximo) {
    while (true) {
        cout << corTexto << "  " << mensagem << RESET;
        istringstream entrada(leLinha());
        int valor;
        char sobra;
        if (entrada >> valor && !(entrada >> sobra) && valor >= minimo && valor <= maximo) {
            return valor;
        }
        cout << VERMELHO << "  [!] Entrada invalida. Digite um numero inteiro entre "
             << formataNumero(minimo) << " e " << formataNumero(maximo) << "." << RESET << endl;
    }
}

// ------------------------------------------------------------
// Funcao auxiliar lerDouble: le um real entre minimo e maximo.
// ------------------------------------------------------------
double lerDouble(const string &mensagem, double minimo, double maximo) {
    while (true) {
        cout << corTexto << "  " << mensagem << RESET;
        istringstream entrada(leLinha());
        double valor;
        char sobra;
        if (entrada >> valor && !(entrada >> sobra) && valor >= minimo && valor <= maximo) {
            return valor;
        }
        cout << VERMELHO << "  [!] Entrada invalida. Digite um numero entre "
             << formataNumero(minimo) << " e " << formataNumero(maximo) << "." << RESET << endl;
    }
}

// ------------------------------------------------------------
// Funcao auxiliar lerMesAno: le a data no formato MM/AAAA.
// ------------------------------------------------------------
string lerMesAno(const string &mensagem) {
    while (true) {
        cout << corTexto << "  " << mensagem << RESET;
        string texto = leLinha();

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
// Funcao auxiliar lerCliente: nome ou codigo do cliente (1 a 20
// caracteres, sem ',', ';' ou '|').
// ------------------------------------------------------------
string lerCliente(const string &mensagem) {
    while (true) {
        cout << corTexto << "  " << mensagem << RESET;
        string texto = leLinha();
        size_t inicio = texto.find_first_not_of(" \t");
        texto = (inicio == string::npos) ? "" : texto.substr(inicio);

        if (!texto.empty() && texto.length() <= 20 && texto.find_first_of(",;|") == string::npos) {
            return texto;
        }
        cout << VERMELHO << "  [!] Cliente invalido. Use de 1 a 20 caracteres, sem ',', ';' ou '|'." << RESET << endl;
    }
}

// ------------------------------------------------------------
// Funcao auxiliar leClienteEMes: le cliente e mes/ano. Nao deixa
// repetir o mesmo mes para o mesmo cliente.
// ------------------------------------------------------------
void leClienteEMes(PerfilFinanceiro &perfil, GerenciadorFinanceiro &gerenciador) {
    while (true) {
        perfil.setCliente(lerCliente("Cliente (nome ou codigo): "));
        perfil.setMesAno(lerMesAno("Mes/Ano de Referencia (MM/AAAA): "));
        if (!gerenciador.existeMes(perfil.getCliente(), perfil.getMesAno())) {
            return;
        }
        cout << VERMELHO << "  [!] O cliente " << perfil.getCliente() << " ja tem perfil em "
             << perfil.getMesAno() << ". Exclua o antigo ou escolha outro mes." << RESET << endl;
    }
}

// ------------------------------------------------------------
// Funcao auxiliar escolheOpcao: mostra as opcoes em portugues e
// retorna o valor em ingles usado pelo modelo.
// ------------------------------------------------------------
string escolheOpcao(const string &titulo, const vector <string> &opcoes,
                    const vector <string> &rotulos) {
    cout << "\n" << corTexto << "  " << titulo << RESET << endl;
    for (unsigned i = 0; i < rotulos.size(); i++) {
        cout << corTexto << "    [" << setw(2) << setfill('0') << right << (i + 1)
             << setfill(' ') << left << "] "
             << rotulos[i] << RESET << endl;
    }
    int escolha = lerInteiro("Escolha: ", 1, (int) opcoes.size());
    cout << endl;
    return opcoes[escolha - 1];
}

// ------------------------------------------------------------
// Funcao auxiliar traduz: nome em portugues de um valor do modelo.
// ------------------------------------------------------------
string traduz(const string &valor, const vector <string> &opcoes,
              const vector <string> &rotulos) {
    for (unsigned i = 0; i < opcoes.size(); i++) {
        if (opcoes[i] == valor) return rotulos[i];
    }
    return valor;
}

// ------------------------------------------------------------
// Funcao auxiliar lePerfilSimplificado: le cliente, mes/ano e os 5 dados.
// ------------------------------------------------------------
PerfilFinanceiro lePerfilSimplificado(GerenciadorFinanceiro &gerenciador) {
    PerfilFinanceiro perfil;
    perfil.setTipo('S');
    corTexto = ROXO;

    cout << "\n  " << ROXO << NEGRITO << "--- CADASTRO DE PERFIL (SIMPLIFICADO) ---" << RESET << "\n" << endl;
    leClienteEMes(perfil, gerenciador);
    perfil.setRenda(lerDouble("Renda Mensal (R$): ", 0.0, 1e9));
    perfil.setGastoTotal(lerDouble("Gasto Total do Mes (R$): ", 0.0, 1e9));
    perfil.setScore(lerDouble("Score de Credito (0 a 1000): ", 0.0, 1000.0));
    perfil.setCategoria(escolheOpcao("Categoria Principal de Gasto:", CATEGORIAS, CATEGORIAS_PT));
    perfil.setNivelEstresse(escolheOpcao("Nivel de Estresse Financeiro:", NIVEIS_ESTRESSE, NIVEIS_ESTRESSE_PT));
    corTexto = CINZA_TEXTO;
    return perfil;
}

// ------------------------------------------------------------
// Funcao auxiliar lePerfilDetalhado: le cliente, mes/ano e as 19 entradas.
// ------------------------------------------------------------
PerfilFinanceiro lePerfilDetalhado(GerenciadorFinanceiro &gerenciador) {
    PerfilFinanceiro perfil;
    perfil.setTipo('D');
    corTexto = ROXO;

    cout << "\n  " << ROXO << NEGRITO << "--- CADASTRO DE PERFIL (DETALHADO) ---" << RESET << "\n" << endl;
    leClienteEMes(perfil, gerenciador);

    cout << "\n  " << ROXO << NEGRITO << "[Bloco 1: Perfil do Cliente]" << RESET << "\n" << endl;
    perfil.setRenda(lerDouble("Renda Mensal (R$): ", 0.0, 1e9));
    perfil.setScore(lerDouble("Score de Credito (0 a 1000): ", 0.0, 1000.0));
    perfil.setTipoRenda(escolheOpcao("Tipo de Renda:", TIPOS_RENDA, TIPOS_RENDA_PT));
    perfil.setNivelEstresse(escolheOpcao("Nivel de Estresse Financeiro:", NIVEIS_ESTRESSE, NIVEIS_ESTRESSE_PT));
    perfil.setCategoria(escolheOpcao("Categoria Principal de Gasto:", CATEGORIAS, CATEGORIAS_PT));

    cout << "\n  " << ROXO << NEGRITO << "[Bloco 2: Dividas e Custos Fixos]" << RESET << "\n" << endl;
    perfil.setGastoTotal(lerDouble("Gasto Total do Mes (R$): ", 0.0, 1e9));
    perfil.setTaxaEndividamento(lerDouble("Taxa de Endividamento (ex: 0.30 para 30%): ", 0.0, 1.0));
    perfil.setPagamentoEmprestimo(lerDouble("Pagamento Mensal de Emprestimos (R$): ", 0.0, 1e9));
    perfil.setAluguel(lerDouble("Aluguel ou Financiamento Imobiliario (R$): ", 0.0, 1e9));

    cout << "\n  " << ROXO << NEGRITO << "[Bloco 3: Comportamento Financeiro]" << RESET << "\n" << endl;
    perfil.setValorInvestido(lerDouble("Valor Investido no Mes (R$): ", 0.0, 1e9));
    perfil.setFundoEmergencia(lerDouble("Fundo de Emergencia (R$): ", 0.0, 1e9));
    perfil.setQtdAssinaturas(lerInteiro("Quantidade de Assinaturas Ativas: ", 0, 1000));
    perfil.setQtdTransacoes(lerInteiro("Quantidade de Transacoes no Mes: ", 0, 100000));
    perfil.setTaxaPoupanca(lerDouble("Taxa de Poupanca (ex: 0.10 para 10%): ", 0.0, 1.0));
    perfil.setMetaOrcamento(lerDouble("Meta de Orcamento Mensal (R$): ", 0.0, 1e9));
    perfil.setCenarioEconomico(escolheOpcao("Cenario Economico:", CENARIOS, CENARIOS_PT));
    perfil.setFluxoCaixa(escolheOpcao("Status do Fluxo de Caixa:", FLUXOS_CAIXA, FLUXOS_CAIXA_PT));
    perfil.setNotaAconselhamento(lerDouble("Nota de Aconselhamento Financeiro (0 a 100): ", 0.0, 100.0));
    perfil.setFlagFraude(lerInteiro("Houve Suspeita de Fraude no Mes? (0 - Nao | 1 - Sim): ", 0, 1));
    corTexto = CINZA_TEXTO;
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

    cout << "\n  " << LARANJA << NEGRITO << "--- LISTA DE PERFIS CADASTRADOS ---" << RESET << "\n" << endl;
    cout << LARANJA << NEGRITO << left
         << "  " << setw(5) << "ID" << setw(14) << "Cliente" << setw(9) << "Mes/Ano" << setw(6) << "Tipo"
         << setw(13) << "Renda (R$)" << setw(13) << "Gasto (R$)" << setw(8) << "Score"
         << setw(16) << "Categoria" << "Estresse" << RESET << endl;
    cout << LARANJA << "  " << string(92, '-') << endl;

    cout << fixed << setprecision(2);
    for (unsigned i = 0; i < perfis.size(); i++) {
        cout << "  " << setw(5) << perfis[i].getId()
             << setw(14) << perfis[i].getCliente().substr(0, 13)
             << setw(9) << perfis[i].getMesAno()
             << setw(6) << perfis[i].getTipo()
             << setw(13) << perfis[i].getRenda()
             << setw(13) << perfis[i].getGastoTotal()
             << setw(8) << setprecision(0) << perfis[i].getScore() << setprecision(2)
             << setw(16) << traduz(perfis[i].getCategoria(), CATEGORIAS, CATEGORIAS_PT)
             << traduz(perfis[i].getNivelEstresse(), NIVEIS_ESTRESSE, NIVEIS_ESTRESSE_PT) << endl;
    }
    cout << "  " << string(92, '-') << RESET << endl;
    cout << LARANJA << "  Tipo: S = Simplificado | D = Detalhado" << RESET << endl;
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
        opcao = lerInteiro("Escolha uma Opcao: ", 1, OPCAO_SAIR);

        // -----------------------------------------------------
        // Opcoes 1 e 2: Cadastro
        // -----------------------------------------------------
        if (opcao == 1 || opcao == 2) {
            PerfilFinanceiro perfil = (opcao == 1) ? lePerfilSimplificado(gerenciador)
                                                   : lePerfilDetalhado(gerenciador);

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
            int id = lerInteiro("ID do Perfil a Excluir: ", 1, 2147483647);

            if (gerenciador.excluiPerfil(id)) {
                cout << VERDE << "\n  [OK] Perfil " << id << " excluido com sucesso!" << RESET << endl;
                cout << CINZA_TEXTO << "  Os IDs dos perfis seguintes foram reorganizados (sem buracos)." << RESET << endl;
            } else {
                cout << VERMELHO << "\n  [!] Perfil " << id << " nao encontrado." << RESET << endl;
            }
        }

        // -----------------------------------------------------
        // Opcao 5: Previsao (Python)
        // -----------------------------------------------------
        else if (opcao == 5) {
            int id = lerInteiro("ID do Perfil para a Previsao: ", 1, 2147483647);
            string dados;

            if (!gerenciador.buscaDadosPrevisao(id, dados)) {
                cout << VERMELHO << "\n  [!] Perfil " << id << " nao encontrado." << RESET << endl;
                continue;
            }

            PerfilFinanceiro perfil;
            gerenciador.buscaPerfil(id, perfil);
            cout << CINZA_TEXTO << "  Cliente " << perfil.getCliente() << ", mes " << perfil.getMesAno()
                 << ". Calculando previsao no Python..." << RESET << endl;
            try {
                // Relatorio em verde, erro em vermelho.
                string relatorio = motor.prever(dados);
                bool erro = relatorio.find("[ERRO]") != string::npos;
                cout << "\n" << (erro ? VERMELHO : VERDE) << relatorio << RESET << endl;
            } catch (PythonException &except) {
                cout << VERMELHO << except.what() << RESET << endl;
            }
        }

    } while (opcao != OPCAO_SAIR);

    cout << "\n  " << CIANO << "Encerrando o Sistema de Analise Financeira Empresarial..." << RESET << "\n" << endl;

    return 0;
}
