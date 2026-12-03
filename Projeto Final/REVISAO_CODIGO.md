# Revisão de código: Sistema de Análise Financeira Empresarial

Revisão do código C++ (main, PerfilFinanceiro, GerenciadorFinanceiro,
MotorPython, PythonException), do SQL (`schema.sql` e `criaTabela`) e da
interface Python ↔ C (`motor_preditivo.prever`).

## 1. Diagnóstico

### Crítico

Nenhum problema crítico encontrado.

- **SQL Injection:** todas as consultas que recebem dados do usuário usam
  `sqlite3_prepare_v2` + `sqlite3_bind_*` + `sqlite3_step`: insert, select
  por ID, delete e o update da renumeração de IDs. A única concatenação
  em SQL é a constante `COLUNAS_PERFIL`, que não tem entrada do usuário.
- **Python C API:** todo objeto novo (`PyUnicode_FromString`,
  `PyTuple_Pack`, `PyObject_CallObject`, `PyObject_Str`,
  `PyObject_GetAttrString`, `PyImport_ImportModule`) recebe `Py_DECREF` /
  `Py_XDECREF` em todos os caminhos, inclusive nos de erro.
  `PySys_GetObject` é referência emprestada e não recebe `Py_DECREF`.
  Erros do Python viram `PythonException` com o tipo e a mensagem do erro,
  sem segmentation fault. `Py_Initialize` e `Py_Finalize` são chamados uma
  vez cada (construtor e destrutor de `MotorPython`).

### Moderado (corrigidos)

| Arquivo | Problema | Correção |
|---|---|---|
| `main.cpp` | `lerInteiro`/`lerDouble` aceitavam `12abc` como 12 e `3 4` como 3 (o `cin >>` parava no primeiro caractere inválido e o resto era descartado). | A linha inteira é lida (`leLinha`) e precisa ser só o número. |
| `gerenciador_financeiro.cpp` | O cadastro simplificado gravava `0` nas 13 colunas do detalhado (ex.: taxa de endividamento 0%), um valor que parece real mas não foi informado. | No simplificado essas colunas ficam `NULL`. |
| `gerenciador_financeiro.cpp` | `excluiPerfil` apagava fora de transação e só depois renumerava. Uma falha no meio deixava o banco com buraco nos IDs. | DELETE e renumeração na mesma transação (`BEGIN` … `COMMIT`/`ROLLBACK`). |
| `gerenciador_financeiro.cpp` | `buscaPerfil`, `excluiPerfil`, `renumeraIds` e `montaHistoricoGastos` ignoravam falhas do SQLite em silêncio; um erro de banco aparecia como "perfil não encontrado". | Retornos de `prepare`/`step`/`exec` checados, com `sqlite3_errmsg` no `cerr`. |
| `gerenciador_financeiro.cpp` | Os retornos de `sqlite3_bind_*` no insert não eram checados. | Checados antes do `step`. |
| `schema.sql` / `criaTabela` | A tabela não tinha nenhuma restrição: aceitava `tipo = 'X'`, score 5000, renda negativa etc. se alguém gravasse fora do programa. | `NOT NULL` nos campos obrigatórios e `CHECK` de faixa/valores. Os `CHECK` só valem para bancos novos (`CREATE TABLE IF NOT EXISTS` não altera um banco que já existe). |
| `motor_python.h` / `gerenciador_financeiro.h` | As classes que liberam recursos no destrutor podiam ser copiadas. Uma cópia faria `Py_DECREF`/`Py_Finalize` ou `sqlite3_close` duas vezes. | Construtor de cópia e `operator=` declarados como privados. |

### Leve (registrados, sem mudança)

- `main.cpp`: na saída por fim de entrada (Ctrl+Z), `exit(0)` não roda os
  destrutores; o banco não fica corrompido (não há transação aberta nesse
  ponto), mas `Py_Finalize` não é chamado.
- `motor_python.cpp`: o retorno de `PyRun_SimpleString` (que adiciona o
  `.venv`) não é checado. Se falhar, o programa segue com os pacotes do
  sistema, e o erro de import aparece na primeira previsão.
- Modelagem: `mes_ano` é texto `MM/AAAA` e a ordenação do histórico usa
  `substr`. Funciona porque o C++ sempre grava nesse formato; duas colunas
  inteiras (`mes`, `ano`) seriam mais simples de consultar.
- Modelagem: a tabela não tem cliente. A regressão linear usa todos os
  perfis como uma única série temporal, então perfis de clientes diferentes
  ou dois perfis do mesmo mês entram juntos na reta.
- Renumerar IDs (pedido do projeto) muda a chave primária de registros que
  já existiam. Num sistema real isso quebraria qualquer referência externa
  ao ID; aqui não há outras tabelas, então é seguro.
- `schema.sql` e `criaTabela` repetem a mesma definição e precisam ser
  mantidos iguais à mão.

## 2. Testes manuais

Rodados nesta revisão (pasta separada, banco de teste):

- [x] Letra no menu (`abc`): mensagem de erro e a pergunta repete.
- [x] Número com lixo (`3abc`, `12abc`): recusado.
- [x] Opção fora da faixa (`9` no menu, `11` na categoria): recusada.
- [x] Previsão e exclusão com o banco vazio / ID inexistente: "Perfil N nao encontrado".
- [x] Listagem com o banco vazio: "Nenhum perfil cadastrado".
- [x] Data inválida (`13/2022`, `abc`) recusada; `1/2026` vira `01/2026`.
- [x] Renda com letras: recusada com o limite por extenso.
- [x] Cadastro simplificado: colunas do detalhado gravadas como NULL.
- [x] Cadastro detalhado: as 19 entradas gravadas.
- [x] Previsão de perfil simplificado e de perfil detalhado.
- [x] Excluir um perfil do meio: os seguintes são renumerados e o próximo cadastro recebe N + 1.
- [x] Banco antigo (sem os CHECK, com buraco nos IDs): abre, renumera e prevê normalmente.
- [x] Fim da entrada (Ctrl+Z / arquivo acabou): o programa encerra em vez de travar.

Para você repetir no seu PC:

- [ ] Digitar só Enter em cada pergunta.
- [ ] Digitar 200 caracteres na data e na renda.
- [ ] Renda `1e9` (aceita) e `1e10` (recusada).
- [ ] Renda negativa, score `1001`, taxa de endividamento `1.5`, fraude `2`.
- [ ] Previsão com só 1 perfil cadastrado (Regressão Linear "Indisponivel").
- [ ] Renomear `melhor_modelo_otimizado.pkl` e fazer uma previsão (erro em vermelho, sem fechar o programa).
- [ ] Renomear `motor_preditivo.py` e fazer uma previsão (erro de import, sem fechar o programa).
- [ ] Rodar pelo PowerShell e pelo terminal MSYS2 UCRT64.
- [ ] Rodar o programa de outra pasta (`.\"Projeto Final"\programa.exe`).
