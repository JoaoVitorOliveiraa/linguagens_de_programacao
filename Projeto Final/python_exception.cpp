// ============================================================
// Arquivo: python_exception.cpp
// Descricao: Implementacao da classe PythonException.
// ============================================================

#include "python_exception.h"

PythonException::PythonException(string msg) : mensagem("[ERRO] Python: " + msg) {}

PythonException::~PythonException() throw() {}

const char * PythonException::what() const throw() {
    return mensagem.c_str();
}
