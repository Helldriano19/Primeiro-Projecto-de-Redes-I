
/*
 * boot.c - Servidor UDP de arranque para a aplicação ddt
 * Protocolo: BQRY x, REG x id ip tcp, UNR x
 * Compilar: make
 */
#define _POSIX_C_SOURCE 200809L
#include <arpa/inet.h>
#include <errno.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#define MAX_RINGS 128
#define BUF 512
#define DEFAULT_PORT 58000

typedef struct {
    int used, ring, id, tcp;
    char ip[INET_ADDRSTRLEN];
} Entry;
static Entry entries[MAX_RINGS];

static Entry *find_ring(int ring) {
    for (int i=0;i<MAX_RINGS;i++)
        if (entries[i].used && entries[i].ring==ring) return &entries[i];
    return NULL;
}
int main(int argc,char **argv) {
    int port=DEFAULT_PORT;
    if(argc>1) port=atoi(argv[1]);
    int s=socket(AF_INET,SOCK_DGRAM,0);
    if(s<0){perror("socket");return 1;}
    struct sockaddr_in a={0};
    a.sin_family=AF_INET; a.sin_addr.s_addr=htonl(INADDR_ANY); a.sin_port=htons((unsigned short)port);
    if(bind(s,(struct sockaddr*)&a,sizeof(a))<0){perror("bind");close(s);return 1;}
    printf("Servidor de arranque UDP activo na porta %d\n",port);
    for(;;) {
        char buf[BUF], reply[BUF]; struct sockaddr_in cli; socklen_t n=sizeof(cli);
        ssize_t r=recvfrom(s,buf,sizeof(buf)-1,0,(struct sockaddr*)&cli,&n);
        if(r<0){if(errno==EINTR)continue;perror("recvfrom");continue;}
        buf[r]='\0'; int ring,id,tcp; char ip[INET_ADDRSTRLEN];
        if(sscanf(buf,"BQRY %d",&ring)==1) {
            Entry *e=find_ring(ring);
            if(!e) snprintf(reply,sizeof(reply),"<EMPTY>");
            else snprintf(reply,sizeof(reply),"<BRSP %d %d %s %d>",ring,e->id,e->ip,e->tcp);
        } else if(sscanf(buf,"REG %d %d %15s %d",&ring,&id,ip,&tcp)==4) {
            Entry *e=find_ring(ring);
            if(!e) for(int i=0;i<MAX_RINGS;i++) if(!entries[i].used){e=&entries[i];break;}
            if(!e) snprintf(reply,sizeof(reply),"<FULL>");
            else {e->used=1;e->ring=ring;e->id=id;e->tcp=tcp;snprintf(e->ip,sizeof(e->ip),"%s",ip);snprintf(reply,sizeof(reply),"<OK>");}
        } else if(sscanf(buf,"UNR %d",&ring)==1) {
            Entry *e=find_ring(ring); if(e)e->used=0; snprintf(reply,sizeof(reply),"<OK>");
        } else snprintf(reply,sizeof(reply),"<ERROR>");
        (void)sendto(s,reply,strlen(reply),0,(struct sockaddr*)&cli,n);
    }
    close(s); return 0;
}
