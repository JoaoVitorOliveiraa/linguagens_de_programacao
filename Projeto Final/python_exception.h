// ============================================================
// Arquivo: python_exception.h
// Descricao: Definicao da classe PythonException, derivada de
//            exception, lancada pela classe MotorPython sempre
//            que ocorre uma falha na Python C API (modulo nao
//            encontrado, funcao inexistente, erro na execucao
//            ou retorno com tipo inesperado).
// ============================================================

#ifndef PYTHON_EXCEPTION_H       // Guarda de inclusao.
#define PYTHON_EXCEPTION_H

#include <stdexcept>
#include <string>

using namespace std;

class PythonException : public exception {
public:
    // Construtor: recebe a mensagem que sera exibida ao usuario.
    PythonException(string);

    virtual ~PythonException() throw();

    // Retorna a mensagem de erro (mesma assinatura usada no Laboratorio 11).
    virtual const char * what() const throw();

private:
    string mensagem;             // Descricao completa do erro.
};

#endif                           // Fim da guarda de inclusao.
