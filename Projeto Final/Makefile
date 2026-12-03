# ============================================================
# Arquivo: Makefile
# Descricao: Compila o Sistema de Analise Financeira, linkando
#            as bibliotecas do Python e do SQLite.
# Uso: make          -> compila tudo (Linux / Mac)
#      mingw32-make  -> compila tudo (Windows: PowerShell, cmd ou
#                       terminal MSYS2 UCRT64)
#      make run      -> compila e executa o programa
#      make deps     -> cria o .venv e instala os pacotes (Linux)
#      make modelo   -> gera os .pkl de novo (treinamento_modelo.py)
#      make clean    -> remove arquivos objeto e executavel
# Compativel com Windows (mingw32-make) e Linux/Mac (make).
# ============================================================

CXX = g++
CXXFLAGS = -Wall -std=c++11

# Python usado para compilar e para os alvos deps/modelo.
PYTHON = python3

# Detecta o sistema operacional.
ifeq ($(OS), Windows_NT)
    EXE = programa.exe
    VENV_PY = .venv/Scripts/python

    # Pasta de instalacao do Python (MSYS2), usada pelo MotorPython.
    PY_HOME := $(shell $(PYTHON) -c "import sys; print(sys.prefix.replace(chr(92), '/'))")

    # Sem saida: o "python3" do PATH nao e o do MSYS2 (ex.: o atalho da
    # Microsoft Store em WindowsApps). Para aqui com a dica.
    ifeq ($(strip $(PY_HOME)),)
        $(error O comando $(PYTHON) nao respondeu. Coloque C:\msys64\ucrt64\bin no inicio do PATH ou compile no terminal MSYS2 UCRT64)
    endif
    $(info Python usado na compilacao: $(PY_HOME))

    # O python3-config do MSYS2 e um script de shell e nao roda no
    # PowerShell/cmd (era ele que gerava "O sistema nao pode encontrar
    # o caminho especificado"). O pkg-config funciona nos dois.
    PY_INC := $(shell pkg-config --cflags python3-embed) -DPYTHON_HOME=\"$(PY_HOME)\"
    PY_LIB := $(shell pkg-config --libs python3-embed)

    # libstdc++ e libgcc embutidos no executavel: assim ele nao usa as
    # DLLs de mesmo nome de outros programas que estejam no PATH.
    LDFLAGS = -static-libstdc++ -static-libgcc

    # A pasta bin do MSYS2 vai primeiro no PATH dos comandos do make
    # (python do alvo modelo e o programa do alvo run).
    export PATH := $(subst /,\,$(PY_HOME))\bin;$(PATH)

    # No terminal MSYS2 (MSYSTEM definido) os comandos rodam no sh;
    # no PowerShell/cmd rodam no cmd.exe, que nao tem rm nem "./".
    ifdef MSYSTEM
        RM = rm -f
        RUN = ./$(EXE)
    else
        RM = del /Q /F
        RUN = $(EXE)
    endif
else
    EXE = programa
    VENV_PY = .venv/bin/python
    PY_INC := $(shell python3-config --includes 2>/dev/null || pkg-config --cflags python3-embed)
    PY_LIB := $(shell python3-config --ldflags --embed 2>/dev/null || pkg-config --libs python3-embed)
    LDFLAGS =
    RM = rm -f
    RUN = ./$(EXE)
endif

# Bibliotecas do Python e do SQLite.
LIBS = $(PY_LIB) -lsqlite3

# Lista dos arquivos objeto que serao gerados na compilacao.
OBJ = main.o perfil_financeiro.o gerenciador_financeiro.o motor_python.o python_exception.o

# Alvo padrao: gera o executavel final.
all: programa

# O executavel depende de todos os arquivos objeto.
programa: $(OBJ)
	$(CXX) $(CXXFLAGS) -o $(EXE) $(OBJ) $(LDFLAGS) $(LIBS)

# Compila main.cpp.
main.o: main.cpp motor_python.h python_exception.h gerenciador_financeiro.h perfil_financeiro.h
	$(CXX) $(CXXFLAGS) $(PY_INC) -c main.cpp

# Compila perfil_financeiro.cpp.
perfil_financeiro.o: perfil_financeiro.cpp perfil_financeiro.h
	$(CXX) $(CXXFLAGS) -c perfil_financeiro.cpp

# Compila gerenciador_financeiro.cpp.
gerenciador_financeiro.o: gerenciador_financeiro.cpp gerenciador_financeiro.h perfil_financeiro.h
	$(CXX) $(CXXFLAGS) -c gerenciador_financeiro.cpp

# Compila motor_python.cpp.
motor_python.o: motor_python.cpp motor_python.h python_exception.h
	$(CXX) $(CXXFLAGS) $(PY_INC) -c motor_python.cpp

# Compila python_exception.cpp.
python_exception.o: python_exception.cpp python_exception.h
	$(CXX) $(CXXFLAGS) -c python_exception.cpp

# Executa o programa.
run: programa
	$(RUN)

# Cria o ambiente virtual .venv e instala os pacotes do requirements.txt.
# O programa usa o .venv automaticamente se ele existir nesta pasta.
deps:
	$(PYTHON) -m venv .venv
	$(VENV_PY) -m pip install -r requirements.txt

# Gera os .pkl de novo com o scikit-learn instalado. Os graficos da
# analise exploratoria abrem em janelas (feche cada uma para continuar).
# Para treinar sem abrir janelas: make modelo GRAFICOS=0
ifeq ($(GRAFICOS), 0)
modelo: export MPLBACKEND = Agg
endif
modelo:
	$(if $(wildcard $(VENV_PY)*),$(VENV_PY),$(PYTHON)) treinamento_modelo.py

# Remove os arquivos objeto e o executavel.
clean:
	-$(RM) *.o $(EXE)

# Declara alvos que nao sao arquivos.
.PHONY: all programa run deps modelo clean
