/*
 ============================================================================
 Name        : clientUDP_G14.c
 Author      : Davide Paparella
 Version     :
 Copyright   : 
 Description : CLIENT UDP - Esonero Reti di Calcolatori 2026-27
 ============================================================================
 */

#if defined WIN32
#include <winsock2.h>
#else
#define closesocket close
#include <sys/socket.h>
#include <arpa/inet.h>
#include <netdb.h>                  // gethostbyname()
#include <unistd.h>
#endif
#include <stdio.h>
#include <stdlib.h>                 // atoi()
#include <string.h>                 // strlen(), strchr(), memset(), memcpy(), strcspn()

#define BUFFERSIZE 512

void ErrorHandler(char *errorMessage) {
    printf("%s", errorMessage);
}

void ClearWinSock() {
	#if defined WIN32
    WSACleanup();
    #endif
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

    char hostname[BUFFERSIZE];
    char buf[BUFFERSIZE];
    char riga[BUFFERSIZE];
    int port, n, len;

    // Lettura da tastiera del NOME dell'host e della porta
    printf("Inserisci il nome dell'host del server: ");
    if (LeggiRiga(hostname, BUFFERSIZE) < 0) { ClearWinSock(); return -1; }
    printf("Inserisci la porta del server: ");
    if (LeggiRiga(buf, BUFFERSIZE) < 0) { ClearWinSock(); return -1; }
    port = atoi(buf);
    if (port <= 0 || port > 65535) {
        ErrorHandler("Numero di porta non valido.\n");
        ClearWinSock();
        return -1;
    }

    // DNS: da nome dell'host a indirizzo IP
    struct hostent *host = gethostbyname(hostname);
    if (host == NULL) {
        ErrorHandler("gethostbyname() failed: host non trovato.\n");
        ClearWinSock();
        return -1;
    }

    // CREAZIONE DELLA SOCKET (UDP)
    int Csocket;
    Csocket = socket(PF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (Csocket < 0) {
        ErrorHandler("socket creation failed.\n");
        ClearWinSock();
        return -1;
    }

    // COSTRUZIONE DELL'INDIRIZZO DEL SERVER (IP ottenuto dal DNS)
    struct sockaddr_in sad;
    memset(&sad, 0, sizeof(sad));
    sad.sin_family = AF_INET;
    memcpy(&sad.sin_addr, host->h_addr_list[0], host->h_length);
    sad.sin_port = htons(port);
    printf("Server %s risolto in %s\n", hostname, inet_ntoa(sad.sin_addr));

    // Messaggio iniziale (a piacere)
    char *iniziale = "Ciao server";
    len = (int) strlen(iniziale) + 1;
    if (sendto(Csocket, iniziale, len, 0, (struct sockaddr *) &sad, sizeof(sad)) != len) {
        ErrorHandler("sendto() del messaggio iniziale fallita.\n");
        closesocket(Csocket);
        ClearWinSock();
        return -1;
    }

    // Ricezione e stampa di "OK"
    n = recvfrom(Csocket, buf, BUFFERSIZE - 1, 0, NULL, NULL);
    if (n < 0) {
        ErrorHandler("recvfrom() di OK fallita.\n");
        closesocket(Csocket);
        ClearWinSock();
        return -1;
    }
    buf[n] = '\0';
    printf("Server: %s\n", buf);

    // Si ripete finché l'utente non inserisce la stringa vuota
    while (1) {
        printf("Inserisci una stringa alfanumerica (invio a vuoto per terminare): ");
        if (LeggiRiga(riga, BUFFERSIZE) < 0)
            riga[0] = '\0';                     // fine dell'input = stringa vuota

        // Invio al server (anche la stringa vuota: serve a dirgli che abbiamo finito)
        len = (int) strlen(riga) + 1;
        if (sendto(Csocket, riga, len, 0, (struct sockaddr *) &sad, sizeof(sad)) != len) {
            ErrorHandler("sendto() della stringa fallita.\n");
            closesocket(Csocket);
            ClearWinSock();
            return -1;
        }
        if (riga[0] == '\0')
            break;                              // stringa vuota: il client termina

        // Ricezione e visualizzazione della risposta
        n = recvfrom(Csocket, buf, BUFFERSIZE - 1, 0, NULL, NULL);
        if (n < 0) {
            ErrorHandler("recvfrom() della risposta fallita.\n");
            closesocket(Csocket);
            ClearWinSock();
            return -1;
        }
        buf[n] = '\0';
        printf("Stringa ricevuta: %s\n", buf);

        printf("Vocali maiuscole ricevute: ");
        int i;
        for (i = 0; buf[i] != '\0'; i++) {
            if (strchr("AEIOU", buf[i]) != NULL)
                printf("%c ", buf[i]);
        }
        printf("\n");
    }

    closesocket(Csocket);
    ClearWinSock();
    return 0;
}
