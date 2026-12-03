// ============================================================
// Arquivo: motor_python.h
// Descricao: Definicao da classe MotorPython, que faz a
//            ligacao com o Python pela Python C API. Os dados
//            do perfil vao como string para prever(dados_str)
//            de motor_preditivo.py e o resultado volta como
//            string.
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

    // Copia proibida: duas copias dariam Py_DECREF duas vezes nos
    // mesmos objetos e chamariam Py_Finalize duas vezes.
    MotorPython(const MotorPython &);
    MotorPython &operator=(const MotorPython &);
};

#endif                           // Fim da guarda de inclusao.
