// ============================================================
// Arquivo: python_exception.cpp
// Descricao: Implementacao da classe PythonException.
// ============================================================

#include "python_exception.h"

// ------------------------------------------------------------
// Construtor: guarda a mensagem com o prefixo padrao de erro.
// ------------------------------------------------------------
PythonException::PythonException(string msg) : mensagem("[ERRO] Python: " + msg) {}

PythonException::~PythonException() throw() {}

// ------------------------------------------------------------
// what: retorna a mensagem armazenada como string em C.
// ------------------------------------------------------------
const char * PythonException::what() const throw() {
    return mensagem.c_str();
}
