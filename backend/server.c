#define WIN32_LEAN_AND_MEAN
#include "server.h"
#include "database.h"
#include "jogo.h"
#include <winsock2.h>
#include <ws2tcpip.h>
#include <shellapi.h>
#include <objbase.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void enviar_tudo(SOCKET sock, const char *dados, size_t tamanho) {
    size_t enviado = 0;
    while (enviado < tamanho) {
        int n = send(sock, dados + enviado, (int)(tamanho - enviado), 0);
        if (n <= 0) {
            break;
        }
        enviado += (size_t)n;
    }
}

static void enviar_resposta(SOCKET sock, const char *status, const char *tipo,
                            const char *corpo, size_t tamanho_corpo) {
    char cabecalho[512];
    int tam_cab = snprintf(
        cabecalho, sizeof(cabecalho),
        "HTTP/1.1 %s\r\n"
        "Content-Type: %s; charset=utf-8\r\n"
        "Content-Length: %zu\r\n"
        "Connection: close\r\n\r\n",
        status, tipo, tamanho_corpo
    );
    enviar_tudo(sock, cabecalho, (size_t)tam_cab);
    if (tamanho_corpo > 0) {
        enviar_tudo(sock, corpo, tamanho_corpo);
    }
}

static void enviar_arquivo(SOCKET sock, const char *caminho, const char *tipo) {
    FILE *f = fopen(caminho, "rb");
    if (f == NULL) {
        const char *msg = "Arquivo nao encontrado";
        enviar_resposta(sock, "404 Not Found", "text/plain", msg, strlen(msg));
        return;
    }

    fseek(f, 0, SEEK_END);
    long tamanho = ftell(f);
    fseek(f, 0, SEEK_SET);

    if (tamanho < 0) {
        fclose(f);
        const char *msg = "Erro ao ler arquivo";
        enviar_resposta(sock, "500 Internal Server Error", "text/plain", msg, strlen(msg));
        return;
    }

    char *conteudo = malloc((size_t)tamanho + 1);
    if (conteudo == NULL) {
        fclose(f);
        return;
    }

    size_t lido = fread(conteudo, 1, (size_t)tamanho, f);
    fclose(f);

    enviar_resposta(sock, "200 OK", tipo, conteudo, lido);
    free(conteudo);
}

static void abrir_navegador(int porta) {
    char url[64];
    snprintf(url, sizeof(url), "http://localhost:%d", porta);

    CoInitializeEx(NULL, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
    HINSTANCE res = ShellExecuteA(NULL, "open", url, NULL, NULL, SW_SHOWNORMAL);
    if ((INT_PTR)res <= 32) {
        char cmd[128];
        snprintf(cmd, sizeof(cmd), "cmd /c start \"\" \"%s\"", url);
        WinExec(cmd, SW_HIDE);
    }
}

void iniciar_servidor_http(sqlite3 *db, int porta) {
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        fprintf(stderr, "Erro ao inicializar Winsock.\n");
        return;
    }

    SOCKET server_fd = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (server_fd == INVALID_SOCKET) {
        fprintf(stderr, "Erro ao criar socket.\n");
        WSACleanup();
        return;
    }

    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, (const char *)&opt, sizeof(opt));

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK); /* 127.0.0.1 */
    addr.sin_port = htons((unsigned short)porta);

    if (bind(server_fd, (struct sockaddr *)&addr, sizeof(addr)) == SOCKET_ERROR) {
        abrir_navegador(porta);
        closesocket(server_fd);
        WSACleanup();
        return;
    }

    if (listen(server_fd, 10) == SOCKET_ERROR) {
        fprintf(stderr, "Erro ao escutar conexoes.\n");
        closesocket(server_fd);
        WSACleanup();
        return;
    }

    printf("Servidor rodando! Abra no navegador: http://localhost:%d\n", porta);
    printf("Para encerrar, clique em 'Sair' no navegador ou pressione Ctrl+C.\n");
    abrir_navegador(porta);

    bool executando = true;
    while (executando) {
        SOCKET client_fd = accept(server_fd, NULL, NULL);
        if (client_fd == INVALID_SOCKET) {
            continue;
        }

        char req[4096];
        int bytes = recv(client_fd, req, sizeof(req) - 1, 0);
        if (bytes > 0) {
            req[bytes] = '\0';

            char method[16] = {0};
            char path[256] = {0};
            sscanf(req, "%15s %255s", method, path);

            if (strcmp(method, "GET") == 0 &&
                (strcmp(path, "/") == 0 || strcmp(path, "/index.html") == 0)) {
                enviar_arquivo(client_fd, "frontend/index.html", "text/html");
            } else if (strcmp(method, "GET") == 0 && strcmp(path, "/style.css") == 0) {
                enviar_arquivo(client_fd, "frontend/style.css", "text/css");
            } else if (strcmp(method, "GET") == 0 && strcmp(path, "/script.js") == 0) {
                enviar_arquivo(client_fd, "frontend/script.js", "application/javascript");
            } else if (strcmp(method, "GET") == 0 && strcmp(path, "/api/placar") == 0) {
                char json[8192];
                if (db_gerar_json_estado(db, json, sizeof(json))) {
                    enviar_resposta(client_fd, "200 OK", "application/json", json, strlen(json));
                } else {
                    const char *err = "{\"erro\":\"Falha ao ler banco\"}";
                    enviar_resposta(client_fd, "500 Internal Server Error", "application/json", err, strlen(err));
                }
            } else if (strcmp(method, "POST") == 0 && strncmp(path, "/api/jogar?jogada=", 18) == 0) {
                int valor = atoi(path + 18);
                if (valor < JOGADA_PEDRA || valor > JOGADA_TESOURA) {
                    const char *err = "{\"erro\":\"Jogada invalida\"}";
                    enviar_resposta(client_fd, "400 Bad Request", "application/json", err, strlen(err));
                } else {
                    Jogada jogador = (Jogada)valor;
                    Jogada pc = sortear_jogada_pc();
                    Resultado res = avaliar_rodada(jogador, pc);

                    db_salvar_partida(db, "Jogador",
                                      nome_jogada(jogador),
                                      nome_jogada(pc),
                                      nome_resultado(res));

                    char estado[8192];
                    if (db_gerar_json_estado(db, estado, sizeof(estado))) {
                        char resp[8704];
                        snprintf(
                            resp, sizeof(resp),
                            "{\"rodada\":{\"escolhaJogador\":\"%s\",\"escolhaPc\":\"%s\",\"resultado\":\"%s\"},\"estado\":%s}",
                            nome_jogada(jogador), nome_jogada(pc), nome_resultado(res), estado
                        );
                        enviar_resposta(client_fd, "200 OK", "application/json", resp, strlen(resp));
                    }
                }
            } else if (strcmp(method, "POST") == 0 && strcmp(path, "/api/limpar") == 0) {
                if (db_limpar_partidas(db)) {
                    char estado[8192];
                    if (db_gerar_json_estado(db, estado, sizeof(estado))) {
                        enviar_resposta(client_fd, "200 OK", "application/json", estado, strlen(estado));
                    } else {
                        const char *err = "{\"erro\":\"Falha ao ler banco\"}";
                        enviar_resposta(client_fd, "500 Internal Server Error", "application/json", err, strlen(err));
                    }
                } else {
                    const char *err = "{\"erro\":\"Falha ao limpar historico\"}";
                    enviar_resposta(client_fd, "500 Internal Server Error", "application/json", err, strlen(err));
                }
            } else if (strcmp(method, "POST") == 0 && strcmp(path, "/api/sair") == 0) {
                const char *ok = "{\"ok\":true}";
                enviar_resposta(client_fd, "200 OK", "application/json", ok, strlen(ok));
                executando = false;
            } else if (strcmp(path, "/favicon.ico") == 0) {
                enviar_resposta(client_fd, "204 No Content", "text/plain", "", 0);
            } else {
                const char *err = "Rota nao encontrada";
                enviar_resposta(client_fd, "404 Not Found", "text/plain", err, strlen(err));
            }
        }

        closesocket(client_fd);
    }

    closesocket(server_fd);
    WSACleanup();
    printf("Servidor encerrado pelo usuario.\n");
}