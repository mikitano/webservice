*Este projeto foi criado como parte do currículo da 42 por [brendos-](https://github.com/BrenoLSR), [mkitano](https://github.com/mikitano), [namatias](https://github.com/NataliaMatias2024).*

# webserv

Um servidor HTTP/1.1 escrito do zero em **C++98**, não bloqueante e orientado a eventos, inspirado no NGINX.

## Descrição

O **webserv** é um projeto da 42 cujo objetivo é entender, na prática, como funciona o HTTP: abrir sockets, aceitar várias conexões ao mesmo tempo, interpretar requisições, montar respostas com status corretos e executar programas externos via CGI. O servidor pode ser testado com um navegador real, `curl`, `telnet` ou scripts próprios.

### Visão geral

O programa recebe um arquivo de configuração (estilo `server { ... }` do NGINX) e, a partir dele, sobe um ou mais listeners. Todo o I/O (sockets de escuta, clientes e pipes do CGI) passa por **um único `poll()`**, que monitora leitura e escrita ao mesmo tempo. Nenhum `read`/`recv`/`write`/`send` é feito fora do `poll()`, e `errno` nunca é consultado depois dessas operações.

### Funcionalidades

- Métodos **GET**, **POST** e **DELETE** (e **HEAD** em respostas de arquivo)
- Servir sites estáticos, com arquivo `index` padrão e **autoindex** (listagem de diretório) configurável por rota
- **Upload de arquivos** (`multipart/form-data`) para um diretório configurado por rota
- **CGI** por extensão de arquivo (ex.: `.py`, `.php`, `.bla`), com `chdir` para o diretório do script, variáveis de ambiente do CGI e suporte a corpo da requisição e saída com EOF como fim de dados
- Requisições com **`Transfer-Encoding: chunked`** (o corpo é "desagrupado" antes de ir para o CGI)
- **Redirecionamentos** HTTP (`return`)
- **Várias portas / interfaces** (`listen`) servindo conteúdo diferente
- **Páginas de erro** configuráveis por código, com páginas padrão quando não há nenhuma configurada
- **Limite de corpo** (`client_max_body_size`) no server e por location
- **Timeouts** de cliente e de CGI, para que nenhuma requisição trave indefinidamente
- Encerramento limpo com `SIGINT`/`SIGTERM`; `SIGPIPE` ignorado para o servidor não cair quando o cliente desconecta

### Arquitetura

O código está organizado em módulos:

| Módulo | Responsabilidade |
|---|---|
| `config/` | **Lexer** (tokens), **Parser** (diretivas), `ConfigReader`, e o modelo `Config` / `ServerConfig` / `LocationConfig` |
| `network/` | **Server** (loop principal), `SocketServer` (sockets de escuta), `LoopingEvent` (`poll()`), `Client` / `ClientInfo`, `Signal` |
| `http/` | `HttpRequest` (parser incremental), `HttpResponse`, `RequestHandler` (rotas, métodos, autoindex, upload, delete), `HttpSession` (uma por cliente), `FileJob`, `MultipartParser`, `MimeTypes` |
| `cgi/` | `CgiHandler` (fork/exec/pipes/timeout), `CgiEnv`, `CgiAdapter`, `CgiOutputParser`, `PathResolver` |
| `utils/` | `Logger`, `Utils` |

Fluxo de uma requisição:

1. `Server` aceita o cliente no listener e cria um `Client` + uma `HttpSession`.
2. Quando o `poll()` sinaliza leitura, os bytes recebidos são entregues à `HttpSession`.
3. A `HttpSession` faz o parse da requisição, escolhe o server/location, e usa o `RequestHandler` (arquivo estático, upload, delete, redirect ou CGI).
4. Se for CGI, a sessão expõe os fds dos pipes, que o `Server` registra no mesmo `poll()`.
5. A resposta em bytes volta para o `Client` e é enviada quando o `poll()` sinaliza escrita.

## Instruções

### Requisitos

- Linux (ou macOS)
- Compilador `c++` com suporte a C++98
- Para testar CGI: o interpretador correspondente (ex.: `python3`, `php-cgi`)

### Compilação

```bash
make        # compila (-Wall -Wextra -Werror -std=c++98)
make clean  # remove os objetos
make fclean # remove objetos e o executável
make re     # recompila tudo
```

### Execução

```bash
./webserv <arquivo_de_configuracao>
```

Exemplo:

```bash
./webserv conf/default.conf
```

Sem exatamente um argumento, o programa exibe `Usage: ./webserv <config_file>` e encerra. Para ver as mensagens de debug, troque `Logger::SERVER` por `Logger::DEBUG` na chamada `Logger::setLevel` em `main.cpp`.

### Arquivo de configuração

Exemplo comentado:

```nginx
server {
    listen 8080;                      # porta, ou ip:porta (ex.: 127.0.0.1:8080)
    server_name localhost;
    client_max_body_size 1M;          # aceita sufixos K e M
    error_page 404 /errors/404.html;  # página de erro por código

    location / {
        root ./www;
        index index.html;
        allow_methods GET POST DELETE;
        autoindex off;
    }

    location /uploads {
        root ./www/uploads;
        allow_methods GET POST DELETE;
        upload_store ./www/uploads;
        client_max_body_size 10M;     # limite específico desta location
        autoindex on;
    }

    location /cgi-bin {
        root ./www/cgi-bin;
        allow_methods GET POST;
        cgi .py /usr/bin/python3;     # extensão + interpretador
    }

    location /old {
        return 301 /new;              # redirecionamento
    }
}
```

### Testando

```bash
# GET
curl -i http://localhost:8080/

# Upload
curl -i -F "file=@foto.png" http://localhost:8080/uploads

# DELETE
curl -i -X DELETE http://localhost:8080/uploads/foto.png

# Corpo chunked
curl -i -H "Transfer-Encoding: chunked" -d "conteudo" http://localhost:8080/cgi-bin/script.py

# Requisição manual
telnet localhost 8080
```

Também vale testar com o navegador, comparar cabeçalhos com o NGINX, rodar o testador fornecido pela 42 (`cgi_tester`) e escrever scripts de stress (Python/Go) para verificar que o servidor continua de pé com muitos clientes, desconexões no meio da requisição e requisições malformadas.

## Escolhas técnicas

- **Um único `poll()`** para listeners, clientes e pipes de CGI, com monitoramento de leitura e escrita simultâneo.
- **Parser HTTP incremental**: a requisição pode chegar em pedaços; há limites para linha de requisição, headers, quantidade de headers e chunks, devolvendo 4xx apropriados (414, 431, 413 etc.).
- **Uma `HttpSession` por cliente**, que separa a camada de rede (`Server`/`Client`) da camada HTTP.
- **`fork` só para CGI**, com timeout de inatividade e tempo máximo total.
- **Configuração tolerante e validada**: diretivas duplicadas, métodos inválidos, portas fora de 1–65535 e tamanhos inválidos geram erro claro na inicialização.

## Recursos

### Referências

- [RFC 9110 – HTTP Semantics](https://www.rfc-editor.org/rfc/rfc9110)
- [RFC 9112 – HTTP/1.1](https://www.rfc-editor.org/rfc/rfc9112)
- [RFC 3875 – The Common Gateway Interface (CGI) Version 1.1](https://www.rfc-editor.org/rfc/rfc3875)
- [RFC 7578 – multipart/form-data](https://www.rfc-editor.org/rfc/rfc7578)
- [Documentação do NGINX – `ngx_http_core_module`](https://nginx.org/en/docs/http/ngx_http_core_module.html)
- [Beej's Guide to Network Programming](https://beej.us/guide/bgnet/)
- Manuais: `man`

### Uso de IA

A IA foi usada como apoio de estudo e revisão, nunca como substituta do entendimento:

- **Estudo de conceitos:** explicações sobre sockets não bloqueantes, `poll()`, ciclo de vida de uma conexão e integração de pipes de CGI no loop de eventos.
- **Planejamento:** divisão de tarefas do grupo, checklist de pequenas etapas para o loop de conexões e lista de ajustes para integrar a `HttpSession` ao `Server`/`Client`.
- **Revisão:** discussão de trechos de código e de casos de borda (timeouts, desconexões, limites de corpo).
- **Documentação:** rascunho deste README.

Todo o código incluído no projeto foi revisado, testado e é compreendido pelos membros do grupo.

## Autores

- `namatias`: rede (sockets, `poll()`, `Server`, `Client`, sinais, timeouts) e preparação para integração com a `HttpSession`
- `brendos-`: parser HTTP, CGI, `HttpSession` e integração da rede com o CGI
- `mkitano`: parser do arquivo de configuração (`Lexer`, `Parser`, `Config`)
