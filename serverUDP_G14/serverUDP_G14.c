/*
 ============================================================================
 Name        : serverUDP_G14.c
 Author      : Davide Paparella
 Version     :
 Copyright   : 
 Description : SERVER UDP - Esonero Reti di Calcolatori 2026-27
 ============================================================================
 */

#if defined WIN32
#include <winsock2.h>
typedef int addrlen_t;              // su Windows recvfrom() vuole un int
#else
#define closesocket close
#include <sys/socket.h>
#include <arpa/inet.h>
#include <netdb.h>                  // gethostbyaddr()
#include <unistd.h>
typedef socklen_t addrlen_t;        // su Linux/macOS recvfrom() vuole socklen_t
#endif
#include <stdio.h>
#include <stdlib.h>                 // atoi()
#include <string.h>                 // strlen(), strchr(), memset()
#include <ctype.h>                  // toupper()

#define PROTOPORT 27015             // porta di default
#define BUFFERSIZE 512

void ErrorHandler(char *errorMessage) {
    printf("%s", errorMessage);
}

void ClearWinSock() {
	#if defined WIN32
    WSACleanup();
    #endif
}

/* Trasforma in MAIUSCOLO ogni vocale minuscola della stringa */
void ConvertiVocali(char *s) {
    int i;
    for (i = 0; s[i] != '\0'; i++) {
        if (strchr("aeiou", s[i]) != NULL)
            s[i] = (char) toupper((unsigned char) s[i]);
    }
}

int main(int argc, char *argv[]) {
    setvbuf(stdout, NULL, _IONBF, 0);   // stampe subito visibili (utile nella console di Eclipse)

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

#if defined WIN32                   // Inizializzazione di Winsock (solo Windows)
    WSADATA wsaData;
    int iResult = WSAStartup(MAKEWORD(2, 2), &wsaData);
    if (iResult != 0) {
        ErrorHandler("Error at WSAStartup()\n");
        return 0;
    }
#endif

    // CREAZIONE DELLA SOCKET (UDP: SOCK_DGRAM, niente listen() ne' accept())
    int MySocket;
    MySocket = socket(PF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (MySocket < 0) {
        ErrorHandler("socket creation failed.\n");
        ClearWinSock();
        return -1;
    }

    // ASSEGNAZIONE DI UN INDIRIZZO ALLA SOCKET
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

    struct sockaddr_in cad;             // indirizzo del client che ha appena scritto
    struct sockaddr_in current;         // indirizzo del client con cui sto dialogando
    int haveClient = 0;                 // 1 se c'e' una "conversazione" in corso
    addrlen_t cadLen;
    char buf[BUFFERSIZE];
    int n;

    printf("Server UDP in attesa sulla porta %d...\n", port);

    while (1) {                         // Il server resta sempre in attesa
        cadLen = sizeof(cad);
        n = recvfrom(MySocket, buf, BUFFERSIZE - 1, 0, (struct sockaddr *) &cad, &cadLen);
        if (n < 0) {
            ErrorHandler("recvfrom() failed.\n");
            continue;
        }
        buf[n] = '\0';                  // Chiude la stringa, per sicurezza

        // E' lo stesso client con cui sto gia' parlando? (stesso IP e stessa porta)
        int stessoClient = haveClient
                && cad.sin_addr.s_addr == current.sin_addr.s_addr
                && cad.sin_port == current.sin_port;

        if (!stessoClient) {
            // Nuovo client -> questo e' il suo messaggio iniziale
            current = cad;
            haveClient = 1;

            // Da indirizzo IP a nome dell'host (DNS "inverso")
            struct hostent *host = gethostbyaddr((char *) &cad.sin_addr, 4, AF_INET);
            char *nomehost;
            if (host != NULL)
                nomehost = host->h_name;
            else
                nomehost = inet_ntoa(cad.sin_addr);     // se il nome non si trova uso l'IP
            // "MSG" della traccia = il messaggio inviato dal client
            printf("%s ricevuto dal client con nomehost: %s\n", buf, nomehost);

            // Invio di "OK" (con il '\0' finale)
            if (sendto(MySocket, "OK", 3, 0, (struct sockaddr *) &cad, sizeof(cad)) != 3)
                ErrorHandler("sendto() di OK fallita.\n");
        } else {
            if (buf[0] == '\0') {
                // Il client ha inserito la stringa vuota: la conversazione e' finita
                printf("Il client ha terminato. In attesa di altri pacchetti...\n");
                haveClient = 0;
            } else {
                // Vocali in MAIUSCOLO e risposta allo STESSO client (cad)
                printf("Stringa ricevuta: %s\n", buf);
                ConvertiVocali(buf);
                int len = (int) strlen(buf) + 1;
                if (sendto(MySocket, buf, len, 0, (struct sockaddr *) &cad, sizeof(cad)) != len)
                    ErrorHandler("sendto() della risposta fallita.\n");
            }
        }
    }

    closesocket(MySocket);
    ClearWinSock();
    return 0;
}
