# Sistema de Análise Financeira Empresarial

Projeto Final de Linguagens de Programação (Poli/UFRJ). É um menu em C++ que guarda perfis financeiros de clientes em SQLite e chama um módulo Python, pela **Python C API**, para prever o gasto do próximo mês. A previsão compara uma **Regressão Linear Simples** com o **modelo de Machine Learning** treinado.

## Arquivos

| Arquivo | Função |
|---|---|
| `main.cpp` | Menu interativo e validação das entradas |
| `gerenciador_financeiro.h/.cpp` | CRUD no SQLite (prepared statements) e integração com Python via `<Python.h>` |
| `perfil_financeiro.h/.cpp` | Classe `PerfilFinanceiro` (atributos privados, getters e setters) |
| `motor_preditivo.py` | Função `prever(dados_str)`: estima as features do modo simplificado, calcula a RL (y = ax + b) e roda o modelo `.pkl` |
| `schema.sql` | Estrutura da tabela `perfis` (criada também automaticamente pelo programa) |
| `treinamento_modelo.py`, `funcoes_analise_dados.py` | Treinamento e otimização dos modelos |
| `*.pkl` | Modelo otimizado e transformadores (OneHot, Ordinal, Power, Scaler, PCA) |
| `Makefile` / `CMakeLists.txt` | Compilação |

## Dependências

- g++ com C++17, SQLite3 (biblioteca e cabeçalhos) e Python 3 com cabeçalhos de desenvolvimento.
- Pacotes Python: `numpy`, `pandas`, `joblib` e **`scikit-learn==1.2.2`**.

> Os `.pkl` foram salvos com o scikit-learn 1.2.2. O Random Forest **não abre** a partir do scikit-learn 1.3, que mudou o formato interno das árvores. Se você trocar de versão, rode `treinamento_modelo.py` de novo para gerar os `.pkl` outra vez.

## Como compilar e executar

Sempre execute o programa **de dentro desta pasta**, porque o C++ importa o `motor_preditivo.py` a partir do diretório atual.

### Windows (MSYS2 UCRT64)

```bash
pacman -S mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-sqlite3 mingw-w64-ucrt-x86_64-python
pip install numpy pandas joblib scikit-learn==1.2.2
mingw32-make
./analise_financeira.exe
```

O Makefile e o `main.cpp` usam o Python 3.10 em `C:/msys64/ucrt64`. Se a sua versão do Python for outra, ajuste `PY_INC`/`PY_LIB` no Makefile e o `PYTHONPATH` no `main.cpp`.

### Linux

```bash
sudo apt install g++ make libsqlite3-dev python3-dev
pip install numpy pandas joblib scikit-learn==1.2.2
make            # ou: cmake -S . -B build && cmake --build build
make run        # ou: ./build/analise_financeira
```

## Formato da comunicação C++ → Python

O C++ monta uma única string e a passa em memória para `motor_preditivo.prever`:

```
<features separadas por vírgula>|<histórico de gastos separado por ;>
```

- **Simplificado (5 campos):** `renda,gasto,score,categoria,estresse`, por exemplo `4500.0,3000.0,700.0,Rent,Low|2800;2950;3000`. As features que faltam são estimadas a partir da renda (endividamento de 30%, aluguel de 30% da renda etc.).
- **Detalhado (19 campos):** os 5 campos acima, seguidos de `savings_rate, budget_goal, cenario, endividamento, emprestimo, investimento, assinaturas, reserva, transacoes, tipo_renda, aluguel, fluxo_caixa, advice_score, fraud_flag`.
- **Histórico:** o `gastoTotal` de todos os perfis em ordem cronológica de `mes_ano` (MM/AAAA). A Regressão Linear Simples ajusta y = ax + b sobre esses pontos (x = 1..n) e prevê o ponto x = n + 1. Ela precisa de pelo menos 2 perfis cadastrados.

O Python devolve o relatório como texto. A última linha resume o resultado, por exemplo `RL: 4400.00 | ML: 3014.24 | Tendencia: Queda`.

## Substituindo o modelo

Para usar outro modelo, gere os 6 arquivos `.pkl` com `treinamento_modelo.py` e deixe-os nesta pasta com os mesmos nomes. O `motor_preditivo.py` os carrega a partir da própria pasta.
