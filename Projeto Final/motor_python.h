// ============================================================
// Arquivo: motor_python.h
// Descricao: Classe MotorPython, que chama prever(dados_str)
//            do motor_preditivo.py pela Python C API.
// ============================================================

#ifndef MOTOR_PYTHON_H           // Guarda de inclusao.
#define MOTOR_PYTHON_H

#include <Python.h>
#include <string>
#include "python_exception.h"

using namespace std;

class MotorPython {
public:
    // Construtor: inicia o Python (padrao: motor_preditivo.prever).
    MotorPython(string = "motor_preditivo", string = "prever");

    // Destrutor: finaliza o Python.
    ~MotorPython();

    // Envia os dados ao Python e retorna o relatorio.
    // Em caso de erro lanca PythonException.
    string prever(string);

private:
    string nomeModulo;           // Nome do modulo Python (sem .py).
    string nomeFuncao;           // Nome da funcao chamada no modulo.
    PyObject *modulo;            // Modulo importado.
    PyObject *funcao;            // Funcao prever do modulo.

    // Importa o modulo na primeira previsao.
    void carregaModulo();

    // Retorna o erro atual do Python como texto.
    string obtemErroPython();

    // Retorna o erro de importacao com rastro, Python usado e dica.
    string explicaErroImportacao();

    // Copia proibida (Py_DECREF e Py_Finalize em dobro).
    MotorPython(const MotorPython &);
    MotorPython &operator=(const MotorPython &);
};

#endif                           // Fim da guarda de inclusao.
