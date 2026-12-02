# ============================================================
# Arquivo: Makefile
# Descricao: Automatiza a compilacao do Sistema de Analise
#            Financeira Empresarial, linkando a biblioteca do
#            Python (Python C API) e a biblioteca do SQLite.
# Uso: make          -> compila tudo (Linux / Mac)
#      mingw32-make  -> compila tudo (Windows / MSYS2)
#      make run      -> compila e executa o programa
#      make clean    -> remove arquivos objeto e executavel
# Compativel com Windows (mingw32-make) e Linux/Mac (make).
# ============================================================

CXX = g++
CXXFLAGS = -Wall -std=c++11

# Detecta o sistema operacional para definir os comandos, a extensao
# do executavel e os caminhos do Python embutido.
ifeq ($(OS), Windows_NT)
    RM = del /Q
    EXE = programa.exe
    # Python 3.10 do MSYS2 (UCRT64). Ajuste a versao se necessario.
    PY_INC = -IC:/msys64/ucrt64/include/python3.10
    PY_LIB = -LC:/msys64/ucrt64/lib -lpython3.10
else
    RM = rm -f
    EXE = programa
    # O pacote "python3-embed" fornece o -lpython3.x necessario para
    # embutir o interpretador (o pacote "python3" nao linka a biblioteca).
    PY_INC = $(shell pkg-config --cflags python3-embed 2>/dev/null || pkg-config --cflags python3)
    PY_LIB = $(shell pkg-config --libs python3-embed 2>/dev/null || pkg-config --libs python3)
endif

# Bibliotecas linkadas: Python e SQLite.
LIBS = $(PY_LIB) -lsqlite3

# Lista dos arquivos objeto que serao gerados na compilacao.
OBJ = main.o perfil_financeiro.o gerenciador_financeiro.o motor_python.o python_exception.o

# Alvo padrao: gera o executavel final.
all: programa

# O executavel depende de todos os arquivos objeto.
programa: $(OBJ)
	$(CXX) $(CXXFLAGS) -o $(EXE) $(OBJ) $(LIBS)

# Compila main.cpp.
main.o: main.cpp motor_python.h python_exception.h gerenciador_financeiro.h perfil_financeiro.h
	$(CXX) $(CXXFLAGS) $(PY_INC) -c main.cpp

# Compila perfil_financeiro.cpp.
perfil_financeiro.o: perfil_financeiro.cpp perfil_financeiro.h
	$(CXX) $(CXXFLAGS) -c perfil_financeiro.cpp

# Compila gerenciador_financeiro.cpp.
gerenciador_financeiro.o: gerenciador_financeiro.cpp gerenciador_financeiro.h perfil_financeiro.h
	$(CXX) $(CXXFLAGS) -c gerenciador_financeiro.cpp

# Compila motor_python.cpp (precisa dos cabecalhos do Python).
motor_python.o: motor_python.cpp motor_python.h python_exception.h
	$(CXX) $(CXXFLAGS) $(PY_INC) -c motor_python.cpp

# Compila python_exception.cpp.
python_exception.o: python_exception.cpp python_exception.h
	$(CXX) $(CXXFLAGS) -c python_exception.cpp

# Executa o programa (deve rodar nesta pasta, onde estao o .py e os .pkl).
run: programa
	./$(EXE)

# Alvo para limpeza: funciona tanto no Windows quanto no Linux/Mac.
clean:
	$(RM) *.o $(EXE)

# Declara alvos que nao sao arquivos.
.PHONY: all programa run clean
