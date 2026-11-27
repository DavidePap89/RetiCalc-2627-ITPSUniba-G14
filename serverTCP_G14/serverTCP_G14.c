/*
 ============================================================================
 Name        : serverTCP_G14.c
 Author      : Davide Paparella
 Version     :
 Copyright   : 
 Description : SERVER TCP - Esonero Reti di Calcolatori 2026-27
 ============================================================================
 */

#if defined WIN32
#include <winsock2.h>
typedef int addrlen_t;
#else
#define closesocket close
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>
typedef socklen_t addrlen_t;
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define PROTOPORT 27015             // porta di default
#define QLEN 6                      // lunghezza coda delle richieste
#define BUFFERSIZE 512

void ErrorHandler(char *errorMessage) {
    printf("%s", errorMessage);
}

void ClearWinSock() {
#if defined WIN32
    WSACleanup();
#endif
}

int SendString(int sock, char *s) {
	int len = (int) strlen(s) + 1;
    if (send(sock, s, len, 0) != len){
        return -1;
    } else {
    	return 0;
    }
}

int RecvString(int sock, char *buf, int maxLen) {
    int i = 0;
    char c;
    while (i < maxLen - 1) {
        if (recv(sock, &c, 1, 0) <= 0)
            return -1;                          // errore o connessione chiusa
        if (c == '\0') {
            buf[i] = '\0';
            return i;                           // stringa completa
        }
        buf[i++] = c;
    }
    return -1;                                  // stringa troppo lunga
}

/* Dialogo con UN client gia' connesso. Restituisce 0 se ok, -1 se errore */
int HandleTCPClient(int clientSocket) {
    char buf[BUFFERSIZE];
    int n1, n2, n3, res;

    // Invio di "connessione avvenuta"
    if (SendString(clientSocket, "connessione avvenuta") < 0) {
        ErrorHandler("send() del benvenuto fallita.\n");
        return -1;
    }

    // Il client puo' mandare piu' terne, finche' non riceve "QUIT"
    while (1) {
        // Ricezione di n1 n2 n3 (arrivano come testo "n1 n2 n3")
        if (RecvString(clientSocket, buf, BUFFERSIZE) < 0) {
            printf("Il client ha chiuso la connessione.\n");
            return -1;
        }
        if (sscanf(buf, "%d %d %d", &n1, &n2, &n3) != 3) {
            ErrorHandler("Dati ricevuti non validi.\n");
            return -1;
        }

        // Calcolo e visualizzazione
        res = n1 + n2 - n3;
        printf("la somma di %d+%d-%d=%d\n", n1, n2, n3, res);

        // Se res == 100 invia "QUIT", altrimenti invia res
        if (res == 100) {
            if (SendString(clientSocket, "QUIT") < 0) {
                ErrorHandler("send() di QUIT fallita.\n");
                return -1;
            }
            return 0;               // fine dialogo: il server torna ad aspettare un altro client
        }
        sprintf(buf, "%d", res);    // il numero diventa una stringa da inviare
        if (SendString(clientSocket, buf) < 0) {
            ErrorHandler("send() del risultato fallita.\n");
            return -1;
        }
    }
}

int main(int argc, char *argv[]) {
	setvbuf(stdout, NULL, _IONBF, 0);

    // Porta a scelta (da riga di comando), altrimenti quella di default
    int port;
    if (argc > 1) {
        port = atoi(argv[1]);
    } else
        port = PROTOPORT;
    if (port <= 0 || port > 65535) {
        printf("bad port number\n");
        return 0;
    }

#if defined WIN32                   // inizializzazione di Winsock (solo Windows)
    WSADATA wsaData;
    int iResult = WSAStartup(MAKEWORD(2, 2), &wsaData);
    if (iResult != 0) {
        ErrorHandler("Error at WSAStartup()\n");
        return 0;
    }
#endif

    // CREAZIONE DELLA SOCKET
    int MySocket;
    MySocket = socket(PF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (MySocket < 0) {
        ErrorHandler("socket creation failed.\n");
        ClearWinSock();
        return -1;
    }

    // Assegnazione di un indirizzo alla socket
    // INADDR_ANY: il server accetta connessioni su qualsiasi IP della macchina (127.0.0.1 ma anche l'IP di rete), cosi' il client puo' usare quello che vuole
    struct sockaddr_in sad;
    memset(&sad, 0, sizeof(sad));
    sad.sin_family = AF_INET;
    sad.sin_addr.s_addr = htonl(INADDR_ANY);
    sad.sin_port = htons(port);
    if (bind(MySocket, (struct sockaddr *) &sad, sizeof(sad)) < 0) {
        ErrorHandler("bind() failed.\n");
        closesocket(MySocket);
        ClearWinSock();
        return -1;
    }

    // SETTAGGIO DELLA SOCKET ALL'ASCOLTO
    if (listen(MySocket, QLEN) < 0) {
        ErrorHandler("listen() failed.\n");
        closesocket(MySocket);
        ClearWinSock();
        return -1;
    }

    // ACCETTARE UNA NUOVA CONNESSIONE (ciclo infinito: il server resta sempre in ascolto)
    struct sockaddr_in cad;         // indirizzo del client
    int clientSocket;               // socket "temporanea" per parlare col client
    addrlen_t clientLen;

    printf("Server in ascolto sulla porta %d...\n", port);
    while (1) {
        clientLen = sizeof(cad);
        if ((clientSocket = accept(MySocket, (struct sockaddr *) &cad, &clientLen)) < 0) {
            ErrorHandler("accept() failed.\n");
            closesocket(MySocket);
            ClearWinSock();
            return -1;
        }

        // Messaggio con l'IP del client
        printf("Connesso con il client il cui nome IP: %s\n", inet_ntoa(cad.sin_addr));

        HandleTCPClient(clientSocket);

        // Chiusura della connessione con QUESTO client
        closesocket(clientSocket);
        printf("Connessione chiusa. In attesa del prossimo client...\n");
    }

    return 0;
}
