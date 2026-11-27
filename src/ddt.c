
/*
 * ddt.c - Nó da base de dados distribuída
 * TCP: mensagens de texto terminadas em newline. UDP: servidor de arranque.
 * Compilar: make
 */
#define _POSIX_C_SOURCE 200809L
#include <arpa/inet.h>
#include <errno.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <unistd.h>

#define DEF_BOOT_IP "192.168.56.21"
#define DEF_BOOT_PORT 58000
#define MAX_LINE 512
#define MOD 64

static int ring_id=-1, node_id=-1, ringport=0, succ_id=-1, pred_id=-1;
static char succ_ip[64]="", pred_ip[64]="";
static int succ_port=0, pred_port=0, listener=-1, pred_fd=-1, succ_fd=-1;
static char boot_ip[64]=DEF_BOOT_IP; static int boot_port=DEF_BOOT_PORT;

static int connect_to(const char *ip,int port) {
    int fd=socket(AF_INET,SOCK_STREAM,0); if(fd<0)return -1;
    struct sockaddr_in a={0}; a.sin_family=AF_INET; a.sin_port=htons((unsigned short)port);
    if(inet_pton(AF_INET,ip,&a.sin_addr)!=1){close(fd);return -1;}
    if(connect(fd,(struct sockaddr*)&a,sizeof(a))<0){close(fd);return -1;} return fd;
}
static int udp_request(const char *msg,char *out,size_t cap) {
    int fd=socket(AF_INET,SOCK_DGRAM,0); if(fd<0)return -1;
    struct timeval tv={2,0}; setsockopt(fd,SOL_SOCKET,SO_RCVTIMEO,&tv,sizeof(tv));
    struct sockaddr_in a={0};a.sin_family=AF_INET;a.sin_port=htons((unsigned short)boot_port);
    if(inet_pton(AF_INET,boot_ip,&a.sin_addr)!=1){close(fd);return -1;}
    if(sendto(fd,msg,strlen(msg),0,(struct sockaddr*)&a,sizeof(a))<0){close(fd);return -1;}
    ssize_t n=recvfrom(fd,out,cap-1,0,NULL,NULL); close(fd);
    if(n<0) return -1;
    out[n]='\0';
    return 0;
}
static int responsible(int k) {
    if(pred_id<0 || node_id==pred_id)return 1;
    if(pred_id<node_id)return k>pred_id && k<=node_id;
    return k>pred_id || k<=node_id; /* intervalo circular */
}
static int start_server(void) {
    listener=socket(AF_INET,SOCK_STREAM,0); if(listener<0)return -1;
    int yes=1;setsockopt(listener,SOL_SOCKET,SO_REUSEADDR,&yes,sizeof(yes));
    struct sockaddr_in a={0};a.sin_family=AF_INET;a.sin_addr.s_addr=htonl(INADDR_ANY);a.sin_port=htons((unsigned short)ringport);
    if(bind(listener,(struct sockaddr*)&a,sizeof(a))<0 || listen(listener,16)<0){perror("TCP server");close(listener);listener=-1;return -1;}
    return 0;
}
static void show(void) {
    if(node_id<0) puts("O nó não pertence a nenhum anel.");
    else printf("Anel: %d | Nó: %d | Sucessor: %d (%s:%d) | Predecessor: %d (%s:%d)\n",
        ring_id,node_id,succ_id,succ_ip,succ_port,pred_id,pred_ip,pred_port);
}
static int set_single(int x,int i) {
    char msg[128],ans[128],ip[64]="127.0.0.1";
    snprintf(msg,sizeof(msg),"BQRY %d",x);
    if(udp_request(msg,ans,sizeof(ans))<0){puts("Falha ao contactar servidor UDP.");return -1;}
    if(strstr(ans,"EMPTY")==NULL){puts("O anel já existe. Use a adesão automática ou join com sucessor explícito.");return -1;}
    snprintf(msg,sizeof(msg),"REG %d %d %s %d",x,i,ip,ringport);
    if(udp_request(msg,ans,sizeof(ans))<0 || strstr(ans,"OK")==NULL){puts("Não foi possível registar o nó.");return -1;}
    ring_id=x;node_id=i;succ_id=i;pred_id=i;snprintf(succ_ip,sizeof(succ_ip),"%s",ip);snprintf(pred_ip,sizeof(pred_ip),"%s",ip);succ_port=pred_port=ringport;
    puts("Nó inicial registado no servidor de arranque.");return 0;
}
static int manual_join(int x,int i,int sid,const char *sip,int sport) {
    if(node_id>=0){puts("O nó já pertence a um anel.");return -1;}
    int fd=connect_to(sip,sport); if(fd<0){perror("connect sucessor");return -1;}
    char msg[256];snprintf(msg,sizeof(msg),"NEW %d 127.0.0.1 %d\n",i,ringport);
    if(write(fd,msg,strlen(msg))<0){perror("write NEW");close(fd);return -1;}
    /* A confirmação pode chegar de forma assíncrona; o servidor remoto deve processar NEW. */
    ring_id=x;node_id=i;succ_id=sid;pred_id=-1;succ_port=sport;snprintf(succ_ip,sizeof(succ_ip),"%s",sip);succ_fd=fd;
    printf("Ligação ao sucessor %d estabelecida. O predecessor será actualizado pelo protocolo CON.\n",sid);
    return 0;
}
static void handle_peer(int fd) {
    char b[MAX_LINE];ssize_t n=read(fd,b,sizeof(b)-1);if(n<=0){if(fd==pred_fd)pred_fd=-1;close(fd);return;}b[n]='\0';
    int id,port;char ip[64];
    if(sscanf(b,"NEW %d %63s %d",&id,ip,&port)==3) {
        /* O novo nó passa a ser predecessor deste nó. */
        pred_id=id;pred_port=port;snprintf(pred_ip,sizeof(pred_ip),"%s",ip);
        if(pred_fd>=0 && pred_fd!=fd) close(pred_fd);
        pred_fd=fd;
        char ans[160];snprintf(ans,sizeof(ans),"CON %d %s %d\n",node_id,"127.0.0.1",ringport);write(fd,ans,strlen(ans));
    } else if(sscanf(b,"CON %d %63s %d",&id,ip,&port)==3) {
        pred_id=id;pred_port=port;snprintf(pred_ip,sizeof(pred_ip),"%s",ip);
        if(pred_fd>=0 && pred_fd!=fd) close(pred_fd);
        pred_fd=fd;
    } else if(strncmp(b,"BOOT",4)==0) {
        puts("Este nó foi promovido a nó de arranque.");
    } else if(strncmp(b,"QRY ",4)==0) {
        int origin,k;if(sscanf(b,"QRY %d %d",&origin,&k)==2) {
            char ans[256];
            if(responsible(k))snprintf(ans,sizeof(ans),"RSP %d %d %d 127.0.0.1 %d\n",origin,k,node_id,ringport);
            else if(succ_fd>=0)snprintf(ans,sizeof(ans),"QRY %d %d\n",origin,k);
            else snprintf(ans,sizeof(ans),"ERROR no-successor\n");
            int out=responsible(k)?pred_fd:succ_fd;if(out>=0)write(out,ans,strlen(ans));
        }
    } else if(strncmp(b,"RSP ",4)==0) {
        int origin,k,owner,port;if(sscanf(b,"RSP %d %d %d %63s %d",&origin,&k,&owner,ip,&port)==5) {
            if(origin==node_id)printf("Responsável por %d: nó %d, localização %s:%d\n",k,owner,ip,port);
            else if(pred_fd>=0)write(pred_fd,b,(size_t)n);
        }
    } else puts("Mensagem de protocolo desconhecida.");
}
static void leave_ring(void) {
    if(node_id<0){puts("O nó não pertence a um anel.");return;}
    if(pred_id==node_id && succ_id==node_id) {
        char msg[64],ans[64];snprintf(msg,sizeof(msg),"UNR %d",ring_id);udp_request(msg,ans,sizeof(ans));
    } else if(pred_fd>=0 && succ_fd>=0) {
        char msg[128];snprintf(msg,sizeof(msg),"CON %d %s %d\n",succ_id,succ_ip,succ_port);write(pred_fd,msg,strlen(msg));
    } else puts("Aviso: ligação de predecessor/sucessor incompleta; anel pode necessitar de recuperação.");
    if(pred_fd>=0) close(pred_fd);
    if(succ_fd>=0) close(succ_fd);
    pred_fd=succ_fd=-1;ring_id=node_id=pred_id=succ_id=-1;succ_port=pred_port=0;
    puts("Nó desligado do anel.");
}
static void search_id(int k) {
    if(node_id<0){puts("Entre num anel primeiro.");return;}
    if(k<0||k>=MOD){puts("O identificador deve estar entre 0 e 63.");return;}
    if(responsible(k)){printf("Responsável por %d: nó %d, localização 127.0.0.1:%d\n",k,node_id,ringport);return;}
    if(succ_fd<0){puts("Não existe sessão TCP de saída para o sucessor.");return;}
    char msg[128];snprintf(msg,sizeof(msg),"QRY %d %d\n",node_id,k);
    if(write(succ_fd,msg,strlen(msg))<0)perror("write QRY");else puts("Pesquisa encaminhada ao sucessor.");
}
int main(int argc,char **argv) {
    for(int a=1;a<argc;a++) {
        if(!strcmp(argv[a],"-t")&&a+1<argc)ringport=atoi(argv[++a]);
        else if(!strcmp(argv[a],"-i")&&a+1<argc)snprintf(boot_ip,sizeof(boot_ip),"%s",argv[++a]);
        else if(!strcmp(argv[a],"-p")&&a+1<argc)boot_port=atoi(argv[++a]);
        else {fprintf(stderr,"Uso: %s [-t ringport] [-i bootIP] [-p bootport]\n",argv[0]);return 1;}
    }
    if(ringport<=0){fprintf(stderr,"Indique uma porta TCP com -t.\n");return 1;}
    if(start_server()<0)return 1;
    printf("ddt activo. TCP=%d, boot=%s:%d\n",ringport,boot_ip,boot_port);
    char line[256];
    for(;;) {
        fd_set r;FD_ZERO(&r);FD_SET(STDIN_FILENO,&r);FD_SET(listener,&r);int max=listener;
        if(pred_fd>=0){FD_SET(pred_fd,&r);if(pred_fd>max)max=pred_fd;}
        if(select(max+1,&r,NULL,NULL,NULL)<0){if(errno==EINTR)continue;perror("select");break;}
        if(FD_ISSET(listener,&r)) {struct sockaddr_in ca;socklen_t cl=sizeof(ca);int fd=accept(listener,(struct sockaddr*)&ca,&cl);if(fd>=0)handle_peer(fd);}
        if(pred_fd>=0 && FD_ISSET(pred_fd,&r))handle_peer(pred_fd);
        if(FD_ISSET(STDIN_FILENO,&r)) {
            if(!fgets(line,sizeof(line),stdin))break;
            int x,i,k,sid,sport;char ip[64];
            if(sscanf(line,"join %d %d %d %63s %d",&x,&i,&sid,ip,&sport)==5)manual_join(x,i,sid,ip,sport);
            else if(sscanf(line,"join %d %d",&x,&i)==2)set_single(x,i);
            else if(sscanf(line,"search %d",&k)==1)search_id(k);
            else if(strncmp(line,"show",4)==0)show();
            else if(strncmp(line,"leave",5)==0)leave_ring();
            else if(strncmp(line,"exit",4)==0){leave_ring();break;}
            else puts("Comandos: join x i | join x i succi succi.IP succi.TCP (ver README), show, search k, leave, exit");
        }
    }
    if(pred_fd>=0) close(pred_fd);
    if(succ_fd>=0) close(succ_fd);
    if(listener>=0) close(listener);
    return 0;
}
