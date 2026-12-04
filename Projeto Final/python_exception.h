// ============================================================
// Arquivo: python_exception.h
// Descricao: Classe PythonException, lancada pela MotorPython.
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
