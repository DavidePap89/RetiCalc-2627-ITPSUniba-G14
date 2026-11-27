/*
 ============================================================================
 Name        : clientTCP_G14.c
 Author      : Davide Paparella
 Version     :
 Copyright   : 
 Description : CLIENT TCP - Esonero Reti di Calcolatori 2026-27
 ============================================================================
 */

#if defined WIN32
#include <winsock2.h>
#else
#define closesocket close
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>
#endif
#include <stdio.h>
#include <stdlib.h>                 // atoi()
#include <string.h>                 // strlen(), strcmp(), memset(), strcspn()

#define BUFFERSIZE 512

void ErrorHandler(char *errorMessage) {
    printf("%s", errorMessage);
}

void ClearWinSock() {
#if defined WIN32
    WSACleanup();
#endif
}

/* Stesse due funzioni del server: ogni stringa viaggia col suo '\0' finale */
int SendString(int sock, char *s) {
    int len = (int) strlen(s) + 1;
    if (send(sock, s, len, 0) != len)
        return -1;
    return 0;
}

int RecvString(int sock, char *buf, int maxLen) {
    int i = 0;
    char c;
    while (i < maxLen - 1) {
        if (recv(sock, &c, 1, 0) <= 0)
            return -1;
        if (c == '\0') {
            buf[i] = '\0';
            return i;
        }
        buf[i++] = c;
    }
    return -1;
}

/* Legge una riga da tastiera (spazi compresi) e toglie l'invio finale.
 * Restituisce 0 se ok, -1 se l'input e' terminato (EOF). */
int LeggiRiga(char *buf, int size) {
    if (fgets(buf, size, stdin) == NULL)
        return -1;
    buf[strcspn(buf, "\r\n")] = '\0';
    return 0;
}

int main(void) {
    setvbuf(stdout, NULL, _IONBF, 0);

#if defined WIN32
    WSADATA wsaData;
    int iResult = WSAStartup(MAKEWORD(2, 2), &wsaData);
    if (iResult != 0) {
        printf("error at WSAStartup\n");
        return -1;
    }
#endif

    char buf[BUFFERSIZE];

    // Lettura da tastiera di IP e porta del server
    char ip[BUFFERSIZE];
    int port;

    printf("Inserisci l'IP del server: ");
    if (LeggiRiga(ip, BUFFERSIZE) < 0) { ClearWinSock(); return -1; }
    printf("Inserisci la porta del server: ");
    if (LeggiRiga(buf, BUFFERSIZE) < 0) { ClearWinSock(); return -1; }
    port = atoi(buf);
    if (port <= 0 || port > 65535) {
        ErrorHandler("Numero di porta non valido.\n");
        ClearWinSock();
        return -1;
    }

    // CREAZIONE DELLA SOCKET
    int Csocket;
    Csocket = socket(PF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (Csocket < 0) {
        ErrorHandler("socket creation failed.\n");
        ClearWinSock();
        return -1;
    }

    // COSTRUZIONE DELL'INDIRIZZO DEL SERVER
    struct sockaddr_in sad;
    memset(&sad, 0, sizeof(sad));
    sad.sin_family = AF_INET;
    sad.sin_addr.s_addr = inet_addr(ip);
    if (sad.sin_addr.s_addr == INADDR_NONE) {       // inet_addr() fallisce con INADDR_NONE
        ErrorHandler("Indirizzo IP non valido.\n");
        closesocket(Csocket);
        ClearWinSock();
        return -1;
    }
    sad.sin_port = htons(port);

    // RICHIESTA DI CONNESSIONE AL SERVER
    if (connect(Csocket, (struct sockaddr *) &sad, sizeof(sad)) < 0) {
        ErrorHandler("Failed to connect.\n");
        closesocket(Csocket);
        ClearWinSock();
        return -1;
    }

    // Ricezione e stampa di "connessione avvenuta"
    if (RecvString(Csocket, buf, BUFFERSIZE) < 0) {
        ErrorHandler("recv() del benvenuto fallita.\n");
        closesocket(Csocket);
        ClearWinSock();
        return -1;
    }
    printf("Server: %s\n", buf);

    // Si ripete finche' il server non risponde "QUIT"
    int n1, n2, n3;
    char riga[BUFFERSIZE];
    char risposta[BUFFERSIZE];

    while (1) {
        // PASSO 7a: lettura dei tre interi (si richiede finche' l'input non e' valido)
        while (1) {
            printf("Inserisci tre interi n1 n2 n3 (separati da spazio): ");
            if (LeggiRiga(riga, BUFFERSIZE) < 0) {          // EOF sull'input: si esce
                closesocket(Csocket);
                ClearWinSock();
                return -1;
            }
            if (sscanf(riga, "%d %d %d", &n1, &n2, &n3) == 3)
                break;
            printf("Input non valido, riprova.\n");
        }

        // Invio al server (come testo "n1 n2 n3")
        sprintf(buf, "%d %d %d", n1, n2, n3);
        if (SendString(Csocket, buf) < 0) {
            ErrorHandler("send() dei numeri fallita.\n");
            closesocket(Csocket);
            ClearWinSock();
            return -1;
        }

        // Ricezione e visualizzazione della risposta
        if (RecvString(Csocket, risposta, BUFFERSIZE) < 0) {
            ErrorHandler("recv() della risposta fallita.\n");
            closesocket(Csocket);
            ClearWinSock();
            return -1;
        }
        printf("Ricevuto dal server: %s\n", risposta);

        // "QUIT" -> chiusura e fine; altrimenti stampa res e si ripete dal passo 7
        if (strcmp(risposta, "QUIT") == 0)
            break;
        printf("Risultato res = %d\n", atoi(risposta));
    }

    // Chiusura della connessione e fine del processo
    closesocket(Csocket);
    ClearWinSock();
    return 0;
}
