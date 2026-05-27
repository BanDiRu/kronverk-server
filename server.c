#include <stdio.h>
#include <sys/socket.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <netinet/in.h>
#include <unistd.h>
#include <fcntl.h>
#include <string.h>
#include <signal.h>
#include <pthread.h>
#include <stdlib.h>

#define PORT 8080
#define BUFFER 4096
#define POTOKI 8
#define ZAGOLOVOK "HTTP/1.1 200 OK\r\nContent-Type: text/html\r\nConnection: close\r\n\r\n"

typedef struct {
    int klient;
} zapros;

void obrabotchik(void* arg) {
    zapros z = *(zapros*)arg;
    char buf[BUFFER];
    read(z.klient, buf, BUFFER);
    
    int fayl = open("index.html", O_RDONLY);
    struct stat st;
    fstat(fayl, &st);
    char* dannye = mmap(0, st.st_size, PROT_READ, MAP_PRIVATE, fayl, 0);
    
    write(z.klient, ZAGOLOVOK, strlen(ZAGOLOVOK));
    write(z.klient, dannye, st.st_size);
    
    char log[128];
    int dlina = snprintf(log, 128, "[PID %d] Otdal %ld bayt\n", getpid(), st.st_size);
    write(1, log, dlina);
    
    munmap(dannye, st.st_size);
    close(fayl);
    close(z.klient);
    free(arg);
}

int main() {
    signal(SIGPIPE, SIG_IGN);
    int server = socket(AF_INET, SOCK_STREAM, 0);
    int opciya = 1;
    setsockopt(server, SOL_SOCKET, SO_REUSEADDR, &opciya, sizeof(opciya));
    
    struct sockaddr_in adr;
    adr.sin_family = AF_INET;
    adr.sin_port = htons(PORT);
    adr.sin_addr.s_addr = INADDR_ANY;
    bind(server, (struct sockaddr*)&adr, sizeof(adr));
    listen(server, 1000);
    
    write(1, "SERVER KRONVERK NA PORTU 8080\n", 30);
    
    while(1) {
        zapros* z = malloc(sizeof(zapros));
        z->klient = accept(server, 0, 0);
        pthread_t potok;
        pthread_create(&potok, 0, (void*)obrabotchik, z);
        pthread_detach(potok);
    }
}
