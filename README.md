# DDT — Base de Dados Distribuída (RC-I 2026/2027)

Este repositório contém uma **base de implementação em C** para o Projecto de Laboratório 1. O enunciado é a referência funcional: 64 identificadores por anel (`h=6`), servidor de arranque UDP, nós TCP e comandos `join`, `leave`, `show`, `search` e `exit`.

## Conteúdo
- `src/boot.c`: servidor UDP com `BQRY`, `REG` e `UNR`.
- `src/ddt.c`: aplicação de nó, interface de comandos, servidor TCP e multiplexagem com `select()`.
- `Makefile`: compilação dos executáveis `bin/boot` e `bin/ddt`.
- `Vagrantfile`: ambiente Ubuntu com compilador e ferramentas básicas.
- `scripts/`: execução e teste inicial.
- `docs/relatorio.pdf`: relatório técnico de implementação e estado dos testes.

## Compilar
```sh
make
```

## Executar
Terminal 1:
```sh
./bin/boot 58000
```
Terminal 2:
```sh
./bin/ddt -t 59001 -i 127.0.0.1 -p 58000
```
Comandos:
```text
join 7 10
show
search 10
leave
exit
```
O comando `join x i` cria o primeiro nó de um anel vazio e regista-o no servidor de arranque.

A forma de adesão com sucessor explícito prevista no enunciado é:
```text
join x i succi succi.IP succi.TCP
```
Exemplo:
```text
join 7 20 10 127.0.0.1 59001
```

## Estado e limitações importantes
Este pacote é uma **implementação inicial/protótipo**, não uma solução final validada para avaliação. O servidor UDP e a criação/registo do primeiro nó estão implementados. A interface, sockets e estrutura de mensagens TCP estão incluídos, mas a adesão automática completa (`BQRY` → `BRSP` → `ID` → pesquisa → `SUCC`), a actualização coordenada dos dois vizinhos (`NEW`/`CON`), a pesquisa circular completa com resposta inversa (`QRY`/`RSP`) e a saída segura de nós intermédios ainda precisam de integração e testes multi-nó. O comando `join x i` não conclui a adesão de um segundo nó; a operação manual também depende de cooperação do nó remoto e não deve ser considerada robusta.

Não entregar sem completar e testar estes pontos. O documento do professor também exige tratamento de falhas, repositório GitHub privado, Vagrantfile/scripts e relatório PDF. O relatório incluído descreve honestamente o estado actual, em vez de declarar testes que não foram realizados.

## Testes recomendados antes da entrega
1. `make clean all` e corrigir quaisquer avisos.
2. Executar servidor UDP e pelo menos três nós em terminais distintos.
3. Testar identificadores junto ao limite circular (0 e 63).
4. Testar pesquisa para identificadores próprios e remotos.
5. Testar entrada e saída de nó intermédio, nó de arranque e último nó.
6. Interromper deliberadamente uma sessão TCP e verificar recuperação/encerramento gracioso.
7. Confirmar que todos os nós mantêm predecessor e sucessor consistentes.

## Nota académica
Personalize o relatório com os nomes dos integrantes, turma, capturas de execução e resultados reais. O enunciado informa que um modelo de relatório seria disponibilizado posteriormente; este PDF é um modelo técnico provisório, não substitui um eventual template oficial.
