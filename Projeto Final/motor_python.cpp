// ============================================================
// Arquivo: motor_python.cpp
// Descricao: Implementacao da classe MotorPython (Python C API).
//            Toda referencia nova (PyObject *) e liberada com
//            Py_DECREF/Py_XDECREF e toda falha do interpretador
//            e convertida em PythonException.
// ============================================================

#include "motor_python.h"      // Inclui <Python.h> (deve vir antes dos cabecalhos padrao).
#include <iostream>
#include <cstdlib>

// ------------------------------------------------------------
// Construtor: configura o ambiente (no Windows/MSYS2),
// inicializa o interpretador e adiciona o diretorio atual ao
// sys.path para que motor_preditivo.py seja encontrado.
// ------------------------------------------------------------
MotorPython::MotorPython(string modulo, string funcao)
    : nomeModulo(modulo), nomeFuncao(funcao), modulo(NULL), funcao(NULL) {

    #ifdef _WIN32
        // Caminhos do Python instalado pelo MSYS2 (UCRT64).
        _putenv("PYTHONHOME=C:/msys64/ucrt64");
        _putenv("PYTHONPATH=C:/msys64/ucrt64/lib/python3.10;C:/msys64/ucrt64/lib/python3.10/site-packages");
    #endif

    Py_Initialize();

    if (!Py_IsInitialized()) {
        cerr << "[ERRO] Nao foi possivel inicializar o interpretador Python." << endl;
        exit(1);
    }

    // sys.path e uma referencia emprestada: nao deve receber Py_DECREF.
    PyObject *sysPath = PySys_GetObject("path");
    PyObject *diretorio = PyUnicode_FromString(".");
    if (sysPath != NULL && diretorio != NULL) {
        PyList_Insert(sysPath, 0, diretorio);
    }
    Py_XDECREF(diretorio);
}

// ------------------------------------------------------------
// Destrutor: libera a funcao e o modulo e finaliza o Python.
// ------------------------------------------------------------
MotorPython::~MotorPython() {
    Py_XDECREF(funcao);
    Py_XDECREF(modulo);
    Py_Finalize();
}

// ------------------------------------------------------------
// obtemErroPython: le a excecao pendente no interpretador,
// converte para string do C++ e limpa o indicador de erro.
// ------------------------------------------------------------
string MotorPython::obtemErroPython() {
    if (!PyErr_Occurred()) {
        return "erro desconhecido";
    }

    PyObject *tipo, *valor, *rastro;
    PyErr_Fetch(&tipo, &valor, &rastro);         // Passa a posse das referencias para nos.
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
    PyErr_Clear();                               // Garante que nenhum erro fique pendente.
    return texto;
}

// ------------------------------------------------------------
// carregaModulo: importa motor_preditivo.py e obtem a funcao
// prever. E executado apenas uma vez (na primeira previsao),
// pois o carregamento do scikit-learn e dos .pkl e demorado.
// ------------------------------------------------------------
void MotorPython::carregaModulo() {
    if (funcao != NULL) {
        return;                                  // Ja carregado.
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
// prever: converte a string do C++ para str do Python, chama
// prever(dados_str) e converte o retorno de volta para string.
// ------------------------------------------------------------
string MotorPython::prever(string dados) {
    carregaModulo();

    // Conversao C++ -> Python.
    PyObject *argumento = PyUnicode_FromString(dados.c_str());
    if (argumento == NULL) {
        throw PythonException("falha ao converter os dados do perfil (" + obtemErroPython() + ").");
    }

    // A tupla recebe sua propria referencia ao argumento.
    PyObject *argumentos = PyTuple_Pack(1, argumento);
    Py_DECREF(argumento);
    if (argumentos == NULL) {
        throw PythonException("falha ao montar os argumentos (" + obtemErroPython() + ").");
    }

    // Chamada da funcao Python.
    PyObject *retorno = PyObject_CallObject(funcao, argumentos);
    Py_DECREF(argumentos);
    if (retorno == NULL) {
        throw PythonException("erro durante a execucao de " + nomeFuncao + " (" +
                              obtemErroPython() + ").");
    }

    // Conversao Python -> C++.
    if (!PyUnicode_Check(retorno)) {
        Py_DECREF(retorno);
        throw PythonException(nomeFuncao + " deveria retornar uma string.");
    }
    const char *texto = PyUnicode_AsUTF8(retorno);
    if (texto == NULL) {
        Py_DECREF(retorno);
        throw PythonException("falha ao converter o retorno (" + obtemErroPython() + ").");
    }

    string resultado = texto;                    // Copia antes de liberar o objeto Python.
    Py_DECREF(retorno);
    return resultado;
}
