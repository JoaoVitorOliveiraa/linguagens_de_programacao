// ============================================================
// Arquivo: motor_python.cpp
// Descricao: Implementacao da classe MotorPython.
// ============================================================

#include "motor_python.h"      // Python.h vem primeiro.
#include <iostream>
#include <cstdlib>

// ------------------------------------------------------------
// Construtor: inicializa o Python, coloca a pasta atual no
// sys.path (motor_preditivo.py) e, se existir, o ambiente
// virtual .venv da pasta (pacotes instalados pelo pip).
// ------------------------------------------------------------
MotorPython::MotorPython(string modulo, string funcao)
    : nomeModulo(modulo), nomeFuncao(funcao), modulo(NULL), funcao(NULL) {

    #if defined(_WIN32) && defined(PYTHON_HOME)
        // No Windows o Python embutido nao acha a propria instalacao
        // sozinho. PYTHON_HOME vem do Makefile (sys.prefix do Python
        // usado na compilacao). Se o usuario ja definiu, nao muda.
        if (getenv("PYTHONHOME") == NULL) {
            _putenv(("PYTHONHOME=" + string(PYTHON_HOME)).c_str());
        }

        // Coloca a pasta bin do Python (MSYS2) no inicio do PATH. Sem
        // isso, DLLs de mesmo nome de outros programas que vem antes no
        // PATH (ex.: libstdc++-6.dll do PostgreSQL) sao carregadas pelo
        // numpy/scipy/scikit-learn e o Python fecha com erro 0xc0000374.
        string pastaBin = string(PYTHON_HOME) + "\\bin";
        for (size_t i = 0; i < pastaBin.size(); i++) {
            if (pastaBin[i] == '/') pastaBin[i] = '\\';
        }
        const char *pathAtual = getenv("PATH");
        string novoPath = "PATH=" + pastaBin + ";" +
                          (pathAtual != NULL ? pathAtual : "");
        _putenv(novoPath.c_str());
    #endif

    Py_Initialize();

    if (!Py_IsInitialized()) {
        cerr << "[ERRO] Nao foi possivel inicializar o interpretador Python." << endl;
        exit(1);
    }

    // sys.path e referencia emprestada (sem Py_DECREF).
    PyObject *sysPath = PySys_GetObject("path");
    PyObject *diretorio = PyUnicode_FromString(".");
    if (sysPath != NULL && diretorio != NULL) {
        PyList_Insert(sysPath, 0, diretorio);
    }
    Py_XDECREF(diretorio);

    // Pacotes do ambiente virtual .venv (Linux: lib/pythonX.Y, Windows: Lib),
    // colocados antes dos pacotes do sistema.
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
// obtemErroPython: retorna o erro do Python como texto
// ("Tipo: mensagem") e limpa o erro.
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
// carregaModulo: importa o modulo e pega a funcao prever.
// So roda na primeira previsao.
// ------------------------------------------------------------
void MotorPython::carregaModulo() {
    if (funcao != NULL) {
        return;
    }

    modulo = PyImport_ImportModule(nomeModulo.c_str());
    if (modulo == NULL) {
        throw PythonException("nao foi possivel importar " + nomeModulo + ".py (" +
                              obtemErroPython() + "). Execute o programa dentro da pasta do "
                              "projeto e confira se numpy, pandas, joblib e scikit-learn estao instalados.");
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
// prever: chama prever(dados_str) no Python e retorna o
// texto devolvido.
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
