// ============================================================
// Arquivo: motor_python.cpp
// Descricao: Implementacao da classe MotorPython.
// ============================================================

#include "motor_python.h"      // Python.h vem primeiro.
#include <iostream>
#include <cstdlib>
#ifdef _WIN32
#include <windows.h>             // GetFileAttributesA, AddDllDirectory
#endif

// ------------------------------------------------------------
// Construtor: inicia o Python e coloca a pasta atual e o .venv
// (se existir) no sys.path.
// ------------------------------------------------------------
MotorPython::MotorPython(string modulo, string funcao)
    : nomeModulo(modulo), nomeFuncao(funcao), modulo(NULL), funcao(NULL) {

    #if defined(_WIN32) && defined(PYTHON_HOME)
        // PYTHON_HOME vem do Makefile. Sem ele o Python embutido nao
        // acha a propria instalacao no Windows.
        if (getenv("PYTHONHOME") == NULL) {
            _putenv(("PYTHONHOME=" + string(PYTHON_HOME)).c_str());
        }

        // bin do MSYS2 no inicio do PATH, senao DLLs de outros programas
        // (ex.: libstdc++-6.dll do PostgreSQL) derrubam o numpy (0xc0000374).
        string pastaBin = string(PYTHON_HOME) + "\\bin";
        for (size_t i = 0; i < pastaBin.size(); i++) {
            if (pastaBin[i] == '/') pastaBin[i] = '\\';
        }
        const char *pathAtual = getenv("PATH");
        string novoPath = "PATH=" + pastaBin + ";" +
                          (pathAtual != NULL ? pathAtual : "");
        _putenv(novoPath.c_str());

        // Python 3.8+: os .pyd nao buscam DLLs no PATH (erro do binascii),
        // entao registra a pasta bin aqui.
        DWORD atributos = GetFileAttributesA(pastaBin.c_str());
        if (atributos == INVALID_FILE_ATTRIBUTES || !(atributos & FILE_ATTRIBUTE_DIRECTORY)) {
            cerr << "[ERRO] A pasta do Python usada na compilacao nao existe neste computador:\n"
                 << "       " << pastaBin << "\n"
                 << "       Compile de novo nesta maquina: mingw32-make clean e depois mingw32-make." << endl;
        } else {
            typedef void *(WINAPI *TipoAddDllDirectory)(const wchar_t *);
            TipoAddDllDirectory addDllDirectory = (TipoAddDllDirectory)
                (void *) GetProcAddress(GetModuleHandleA("kernel32.dll"), "AddDllDirectory");
            wchar_t pastaW[MAX_PATH];
            if (addDllDirectory != NULL &&
                MultiByteToWideChar(CP_ACP, 0, pastaBin.c_str(), -1, pastaW, MAX_PATH) > 0) {
                addDllDirectory(pastaW);
            }
        }
    #endif

    Py_Initialize();

    if (!Py_IsInitialized()) {
        cerr << "[ERRO] Nao foi possivel inicializar o interpretador Python." << endl;
        exit(1);
    }

    // Referencia emprestada (sem Py_DECREF).
    PyObject *sysPath = PySys_GetObject("path");
    PyObject *diretorio = PyUnicode_FromString(".");
    if (sysPath != NULL && diretorio != NULL) {
        PyList_Insert(sysPath, 0, diretorio);
    }
    Py_XDECREF(diretorio);

    // Pacotes do .venv vem antes dos do sistema.
    PyRun_SimpleString(
        "import glob, site, sys\n"
        "for p in glob.glob('.venv/lib/python%d.%d/site-packages' % sys.version_info[:2])"
        " + glob.glob('.venv/Lib/site-packages'):\n"
        "    site.addsitedir(p)\n"
        "    sys.path.remove(p)\n"
        "    sys.path.insert(1, p)\n");
}

// ------------------------------------------------------------
// Destrutor: libera as referencias e finaliza o Python.
// ------------------------------------------------------------
MotorPython::~MotorPython() {
    Py_XDECREF(funcao);
    Py_XDECREF(modulo);
    Py_Finalize();
}

// ------------------------------------------------------------
// obtemErroPython: erro atual como "Tipo: mensagem" (e limpa o erro).
// ------------------------------------------------------------
string MotorPython::obtemErroPython() {
    if (!PyErr_Occurred()) {
        return "erro desconhecido";
    }

    PyObject *tipo, *valor, *rastro;
    PyErr_Fetch(&tipo, &valor, &rastro);
    PyErr_NormalizeException(&tipo, &valor, &rastro);

    string texto = "erro desconhecido";
    if (tipo != NULL) {
        PyObject *nome = PyObject_GetAttrString(tipo, "__name__");
        if (nome != NULL && PyUnicode_Check(nome)) {
            texto = PyUnicode_AsUTF8(nome);
        }
        Py_XDECREF(nome);
    }
    if (valor != NULL) {
        PyObject *descricao = PyObject_Str(valor);
        if (descricao != NULL && PyUnicode_Check(descricao)) {
            texto += string(": ") + PyUnicode_AsUTF8(descricao);
        }
        Py_XDECREF(descricao);
    }

    Py_XDECREF(tipo);
    Py_XDECREF(valor);
    Py_XDECREF(rastro);
    PyErr_Clear();
    return texto;
}

// ------------------------------------------------------------
// explicaErroImportacao: mensagem de erro do import, com traceback,
// Python embutido e uma dica. Limpa o erro.
// ------------------------------------------------------------
string MotorPython::explicaErroImportacao() {
    if (!PyErr_Occurred()) {
        return "erro desconhecido";
    }

    // ModuleNotFoundError herda de ImportError: testa ele primeiro.
    bool faltaModulo = PyErr_ExceptionMatches(PyExc_ModuleNotFoundError);
    bool erroImport = PyErr_ExceptionMatches(PyExc_ImportError);

    PyObject *tipo, *valor, *rastro;
    PyErr_Fetch(&tipo, &valor, &rastro);
    PyErr_NormalizeException(&tipo, &valor, &rastro);

    // Nome do modulo que faltou (atributo name do ImportError).
    string moduloFaltando;
    if (faltaModulo && valor != NULL) {
        PyObject *nome = PyObject_GetAttrString(valor, "name");
        if (nome != NULL && PyUnicode_Check(nome)) {
            moduloFaltando = PyUnicode_AsUTF8(nome);
        }
        Py_XDECREF(nome);
        PyErr_Clear();
    }

    // Traceback completo; se falhar, so "Tipo: mensagem".
    string detalhe;
    PyObject *modTraceback = PyImport_ImportModule("traceback");
    if (modTraceback != NULL) {
        PyObject *linhas = PyObject_CallMethod(modTraceback, "format_exception", "OOO",
                                               tipo, valor != NULL ? valor : Py_None,
                                               rastro != NULL ? rastro : Py_None);
        if (linhas != NULL) {
            PyObject *vazio = PyUnicode_FromString("");
            PyObject *texto = (vazio != NULL) ? PyUnicode_Join(vazio, linhas) : NULL;
            if (texto != NULL && PyUnicode_Check(texto)) {
                detalhe = PyUnicode_AsUTF8(texto);
            }
            Py_XDECREF(texto);
            Py_XDECREF(vazio);
            Py_DECREF(linhas);
        }
        Py_DECREF(modTraceback);
    }
    PyErr_Clear();
    if (detalhe.empty()) {
        PyErr_Restore(tipo, valor, rastro);   // obtemErroPython libera as referencias.
        detalhe = obtemErroPython() + "\n";
    } else {
        Py_XDECREF(tipo);
        Py_XDECREF(valor);
        Py_XDECREF(rastro);
    }

    // Qual Python esta embutido (versao e pasta).
    string versao = Py_GetVersion();
    versao = versao.substr(0, versao.find(' '));
    string pasta = "?";
    PyObject *prefixo = PySys_GetObject("prefix");    // Referencia emprestada.
    if (prefixo != NULL && PyUnicode_Check(prefixo)) {
        pasta = PyUnicode_AsUTF8(prefixo);
    }

    string mensagem = "------ Erro real do Python ------\n" + detalhe +
                      "--------------------------------\n"
                      "Python embutido no programa: " + versao + " em " + pasta + "\n";

    if (faltaModulo && moduloFaltando == nomeModulo) {
        mensagem += "[DICA] " + nomeModulo + ".py nao foi encontrado. Deixe o executavel "
                    "na mesma pasta do " + nomeModulo + ".py.";
    } else if (faltaModulo) {
        mensagem += "[DICA] O pacote '" + moduloFaltando + "' nao esta instalado NESTE Python "
                    "(o da linha acima). Instalar com o pip de outro Python (python.org, "
                    "Anaconda) nao adianta. "
                #ifdef _WIN32
                    "No MSYS2 UCRT64: pacman -S mingw-w64-ucrt-x86_64-python-<pacote>.";
                #else
                    "Rode: make deps (instala o requirements.txt no .venv desta pasta).";
                #endif
    } else if (erroImport && detalhe.find("DLL load failed") != string::npos) {
        mensagem += "[DICA] Uma DLL exigida por um modulo do Python nao foi encontrada ou e de outra "
                    "versao. Confira se a pasta bin desse Python existe, se esta no inicio do PATH e se "
                    "nao ha outro Python (python.org, Anaconda) antes dela. Depois compile de novo "
                    "(mingw32-make clean e mingw32-make). Veja \"ERRO DE DLL NO WINDOWS\" no README.";
    } else {
        mensagem += "[DICA] O erro aconteceu ao executar " + nomeModulo + ".py (veja o rastro acima). "
                    "Se ele cita o scikit-learn ou um arquivo .pkl, gere os .pkl de novo com: "
                    "mingw32-make modelo GRAFICOS=0 (Linux: make modelo GRAFICOS=0).";
    }
    return mensagem;
}

// ------------------------------------------------------------
// carregaModulo: importa o modulo e pega prever (na primeira previsao).
// ------------------------------------------------------------
void MotorPython::carregaModulo() {
    if (funcao != NULL) {
        return;
    }

    modulo = PyImport_ImportModule(nomeModulo.c_str());
    if (modulo == NULL) {
        throw PythonException("nao foi possivel importar " + nomeModulo + ".py.\n" +
                              explicaErroImportacao());
    }

    funcao = PyObject_GetAttrString(modulo, nomeFuncao.c_str());
    if (funcao == NULL || !PyCallable_Check(funcao)) {
        string detalhe = (funcao == NULL) ? obtemErroPython() : "objeto nao e chamavel";
        Py_XDECREF(funcao);
        funcao = NULL;
        Py_DECREF(modulo);
        modulo = NULL;
        throw PythonException("funcao " + nomeFuncao + " nao encontrada em " +
                              nomeModulo + ".py (" + detalhe + ").");
    }
}

// ------------------------------------------------------------
// prever: chama prever(dados_str) e retorna o relatorio.
// ------------------------------------------------------------
string MotorPython::prever(string dados) {
    carregaModulo();

    // string (C++) para str (Python)
    PyObject *argumento = PyUnicode_FromString(dados.c_str());
    if (argumento == NULL) {
        throw PythonException("falha ao converter os dados do perfil (" + obtemErroPython() + ").");
    }

    PyObject *argumentos = PyTuple_Pack(1, argumento);
    Py_DECREF(argumento);
    if (argumentos == NULL) {
        throw PythonException("falha ao montar os argumentos (" + obtemErroPython() + ").");
    }

    PyObject *retorno = PyObject_CallObject(funcao, argumentos);
    Py_DECREF(argumentos);
    if (retorno == NULL) {
        throw PythonException("erro durante a execucao de " + nomeFuncao + " (" +
                              obtemErroPython() + ").");
    }

    // str (Python) para string (C++)
    if (!PyUnicode_Check(retorno)) {
        Py_DECREF(retorno);
        throw PythonException(nomeFuncao + " deveria retornar uma string.");
    }
    const char *texto = PyUnicode_AsUTF8(retorno);
    if (texto == NULL) {
        Py_DECREF(retorno);
        throw PythonException("falha ao converter o retorno (" + obtemErroPython() + ").");
    }

    string resultado = texto;
    Py_DECREF(retorno);
    return resultado;
}
