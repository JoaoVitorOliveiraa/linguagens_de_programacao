// ============================================================
// Arquivo: motor_python.h
// Descricao: Definicao da classe MotorPython, responsavel pela
//            integracao nativa C++ <-> Python via Python C API
//            (<Python.h>). O construtor inicializa o
//            interpretador e o destrutor o finaliza. A
//            comunicacao e feita apenas em memoria: uma string
//            e passada para a funcao prever(dados_str) de
//            motor_preditivo.py e o texto retornado volta para
//            o C++. Nao ha arquivos intermediarios nem chamadas
//            ao sistema (system/popen).
// ============================================================

#ifndef MOTOR_PYTHON_H           // Guarda de inclusao.
#define MOTOR_PYTHON_H

// Python.h deve ser incluido antes dos cabecalhos padrao.
#include <Python.h>
#include <string>
#include "python_exception.h"

using namespace std;

class MotorPython {
public:
    // Construtor: inicializa o interpretador. O nome do modulo e da
    // funcao possuem valores padrao (motor_preditivo.prever).
    MotorPython(string = "motor_preditivo", string = "prever");

    // Destrutor: libera as referencias e finaliza o interpretador.
    ~MotorPython();

    // Envia a string do perfil ao Python e retorna o relatorio.
    // Lanca PythonException em caso de falha.
    string prever(string);

private:
    string nomeModulo;           // Nome do modulo Python (sem .py).
    string nomeFuncao;           // Nome da funcao chamada no modulo.
    PyObject *modulo;            // Referencia ao modulo importado (NULL ate o 1o uso).
    PyObject *funcao;            // Referencia a funcao do modulo.

    // Importa o modulo e obtem a funcao apenas na primeira previsao.
    void carregaModulo();

    // Converte o erro pendente no interpretador em texto e o limpa.
    string obtemErroPython();
};

#endif                           // Fim da guarda de inclusao.
