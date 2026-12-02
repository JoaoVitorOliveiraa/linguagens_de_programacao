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

// Valores aceitos pelo modelo (os mesmos do dataset, em ingles).
// Sao esses que vao para o banco e para o Python.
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

// Cor das perguntas e listas de opcoes: cinza no menu, roxo durante
// os cadastros (opcoes 1 e 2).
string corTexto = CINZA_TEXTO;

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
// Funcao auxiliar escreveUtf8: escreve um texto UTF-8 na tela.
// No console do Windows (PowerShell/cmd) usa WriteConsoleW, que
// mostra os caracteres de bloco do titulo qualquer que seja a
// pagina de codigo do terminal. Fora dele (MSYS2, Linux, saida
// redirecionada), usa o cout normal.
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
// Funcao auxiliar exibeCabecalho: titulo em blocos, em azul,
// mostrado uma vez ao iniciar o programa.
// ------------------------------------------------------------
void exibeCabecalho() {
    ostringstream banner;
    // \033[?7l desliga a quebra automatica de linha enquanto o titulo
    // (175 colunas) e escrito: num terminal mais estreito cada linha e
    // cortada na borda, em vez de quebrar e desalinhar o desenho.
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
// Funcao auxiliar formataNumero: escreve um limite por extenso
// nas mensagens (1000000000 -> "1.000.000.000", 0.3 -> "0.30"),
// em vez da notacao cientifica do cout (1e+09).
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
// Funcao auxiliar limparBuffer: limpa o erro do cin e o
// que sobrou no buffer.
// ------------------------------------------------------------
void limparBuffer() {
    // Fim da entrada (Ctrl+Z / Ctrl+D ou arquivo redirecionado acabou):
    // encerra em vez de repetir a pergunta para sempre.
    if (cin.eof()) {
        cout << "\n" << RESET << endl;
        exit(0);
    }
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
        cout << corTexto << "  " << mensagem << RESET;
        if (cin >> valor && valor >= minimo && valor <= maximo) {
            cin.ignore(1000, '\n');
            return valor;
        }
        cout << VERMELHO << "  [!] Entrada invalida. Digite um numero inteiro entre "
             << formataNumero(minimo) << " e " << formataNumero(maximo) << "." << RESET << endl;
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
        cout << corTexto << "  " << mensagem << RESET;
        if (cin >> valor && valor >= minimo && valor <= maximo) {
            cin.ignore(1000, '\n');
            return valor;
        }
        cout << VERMELHO << "  [!] Entrada invalida. Digite um numero entre "
             << formataNumero(minimo) << " e " << formataNumero(maximo) << "." << RESET << endl;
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
        cout << corTexto << "  " << mensagem << RESET;
        if (!getline(cin, texto)) {
            limparBuffer();      // Fim da entrada: encerra.
        }
        // Remove espacos e o \r que sobra em entradas vindas do Windows.
        while (!texto.empty() && isspace((unsigned char) texto[texto.length() - 1])) {
            texto.erase(texto.length() - 1);
        }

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
// Funcao auxiliar escolheOpcao: mostra as opcoes numeradas com
// os nomes em portugues (rotulos) e retorna o valor em ingles
// correspondente (opcoes), que e o que o modelo entende.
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
// Funcao auxiliar traduz: devolve o nome em portugues de um
// valor em ingles (ou o proprio valor, se nao estiver na lista).
// ------------------------------------------------------------
string traduz(const string &valor, const vector <string> &opcoes,
              const vector <string> &rotulos) {
    for (unsigned i = 0; i < opcoes.size(); i++) {
        if (opcoes[i] == valor) return rotulos[i];
    }
    return valor;
}

// ------------------------------------------------------------
// Funcao auxiliar lePerfilSimplificado: le mes/ano e os 5
// dados principais.
// ------------------------------------------------------------
PerfilFinanceiro lePerfilSimplificado() {
    PerfilFinanceiro perfil;
    perfil.setTipo('S');
    corTexto = ROXO;

    cout << "\n  " << ROXO << NEGRITO << "--- CADASTRO DE PERFIL (SIMPLIFICADO) ---" << RESET << "\n" << endl;
    perfil.setMesAno(lerMesAno("Mes/Ano de Referencia (MM/AAAA): "));
    perfil.setRenda(lerDouble("Renda Mensal (R$): ", 0.0, 1e9));
    perfil.setGastoTotal(lerDouble("Gasto Total do Mes (R$): ", 0.0, 1e9));
    perfil.setScore(lerDouble("Score de Credito (0 a 1000): ", 0.0, 1000.0));
    perfil.setCategoria(escolheOpcao("Categoria Principal de Gasto:", CATEGORIAS, CATEGORIAS_PT));
    perfil.setNivelEstresse(escolheOpcao("Nivel de Estresse Financeiro:", NIVEIS_ESTRESSE, NIVEIS_ESTRESSE_PT));
    corTexto = CINZA_TEXTO;
    return perfil;
}

// ------------------------------------------------------------
// Funcao auxiliar lePerfilDetalhado: le mes/ano e as 19
// entradas, em tres blocos.
// ------------------------------------------------------------
PerfilFinanceiro lePerfilDetalhado() {
    PerfilFinanceiro perfil;
    perfil.setTipo('D');
    corTexto = ROXO;

    cout << "\n  " << ROXO << NEGRITO << "--- CADASTRO DE PERFIL (DETALHADO) ---" << RESET << "\n" << endl;
    perfil.setMesAno(lerMesAno("Mes/Ano de Referencia (MM/AAAA): "));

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
         << "  " << setw(5) << "ID" << setw(9) << "Mes/Ano" << setw(6) << "Tipo"
         << setw(13) << "Renda (R$)" << setw(13) << "Gasto (R$)" << setw(8) << "Score"
         << setw(16) << "Categoria" << "Estresse" << RESET << endl;
    cout << LARANJA << "  " << string(78, '-') << endl;

    cout << fixed << setprecision(2);
    for (unsigned i = 0; i < perfis.size(); i++) {
        cout << "  " << setw(5) << perfis[i].getId()
             << setw(9) << perfis[i].getMesAno()
             << setw(6) << perfis[i].getTipo()
             << setw(13) << perfis[i].getRenda()
             << setw(13) << perfis[i].getGastoTotal()
             << setw(8) << setprecision(0) << perfis[i].getScore() << setprecision(2)
             << setw(16) << traduz(perfis[i].getCategoria(), CATEGORIAS, CATEGORIAS_PT)
             << traduz(perfis[i].getNivelEstresse(), NIVEIS_ESTRESSE, NIVEIS_ESTRESSE_PT) << endl;
    }
    cout << "  " << string(78, '-') << RESET << endl;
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

            cout << CINZA_TEXTO << "  Calculando previsao no Python..." << RESET << endl;
            try {
                // Relatorio em verde; mensagens de erro do Python em vermelho.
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
