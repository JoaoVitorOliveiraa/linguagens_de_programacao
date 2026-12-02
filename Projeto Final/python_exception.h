// ============================================================
// Arquivo: python_exception.h
// Descricao: Definicao da classe PythonException, lancada
//            pela classe MotorPython quando algo falha na
//            chamada ao Python.
// ============================================================

#ifndef PYTHON_EXCEPTION_H       // Guarda de inclusao.
#define PYTHON_EXCEPTION_H

#include <stdexcept>
#include <string>

using namespace std;

class PythonException : public exception {
public:
    // Construtor: recebe a mensagem de erro.
    PythonException(string);

    virtual ~PythonException() throw();

    virtual const char * what() const throw();

private:
    string mensagem;
};

#endif                           // Fim da guarda de inclusao.
