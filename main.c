#include <stdio.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/un.h>
#include <arpa/inet.h>
#include <pthread.h>

#define MAX_NAME_LENGTH 22

typedef struct {
  int fd;
  char name[MAX_NAME_LENGTH];
}Client;

//Unix domain socket
#define UNIX_SOCK_PATH "/status"
#define LISTEN_BACKLOG 50

//ipv4 domain socket
#define INET_SOCK_ADDR "0.0.0.0"
#define INET_PORT 8686


#define BUFFER_SIZE 10000

#define MAX_CLIENTS 10


#define handle_error(msg) \
do { perror(msg); exit(EXIT_FAILURE); } while (0)


Client clients[MAX_CLIENTS];

int client_count = 0;

void *handle_client(void *arg) {
  int client_fd = *((int *) arg);
  free(arg);
  int client_index = client_count;
  if (client_count < MAX_CLIENTS) {
    clients[client_count].fd = client_fd;
    int bytes_written = snprintf(clients[client_count].name, sizeof(clients[client_count].name), "%d", client_index);
    printf("bytes written: %d", bytes_written);
    client_count++;
  }
  char *welcome_string = "A new user has joined, you can type -n [name] to set a name and feel free to chat to each other. \n";

  for (int i = 0; i < client_count; i++){
    send(clients[i].fd, welcome_string,113,0);
  }
  
  printf("Client connected. Total Clients: %d\n", client_count);

  char buffer[BUFFER_SIZE];
  int bytes_received;

  while((bytes_received = recv(client_fd, buffer, BUFFER_SIZE - 1, 0)) > 0) {
    buffer[bytes_received] = '\0';
    buffer[strcspn(buffer, "\n")] = '\0';
    printf("Recieved from a client: %s\n", buffer);
    char * name_command = "-n ";
    if (strncmp(buffer, name_command,3) == 0 ){
      int name_length = strlen(buffer + 3);
      if (name_length > 0 && name_length < MAX_NAME_LENGTH) {
	strncpy(clients[client_index].name, buffer + 3, name_length);
	clients[client_index].name[name_length] = '\0';
	printf("changed clients name to %s \n", buffer + 3);
	printf("Server has saved client %d's name as: '%s'\n", client_index, clients[client_index].name);
      }
    } else {
      int name_length = strlen(clients[client_index].name);
      char buff_to_send[BUFFER_SIZE];
      int len = snprintf(buff_to_send, sizeof(buff_to_send), "[%s]: %s \n", clients[client_index].name, buffer);
    for (int i = 0; i< client_count; i++) {
      if (clients[i].fd != client_fd) {
	send(clients[i].fd,buff_to_send, len, 0);
      }
    }
    }
  }

  close(client_fd);
  printf("Client disconnected.\n");

  return NULL;
}

int main() {

  
  struct sockaddr_un  my_un_addr, peer_addr;
  struct sockaddr_in  my_in_addr, client_addr;
  socklen_t client_addr_size;
  
  printf("Setting up server \n");
  int sock = socket(AF_INET, SOCK_STREAM, 0);
  if(sock == -1) return 1;

  //inet sock setup
  memset(&my_in_addr, 0, sizeof(my_in_addr));
  my_in_addr.sin_family = AF_INET;
  my_in_addr.sin_port = htons(INET_PORT);
  inet_pton(AF_INET, INET_SOCK_ADDR, &(my_in_addr.sin_addr));

  if(bind(sock, (struct sockaddr *) &my_in_addr, sizeof(my_in_addr)) == -1)
    handle_error("bind");

  printf("Server bound to %s:%d\n", INET_SOCK_ADDR, INET_PORT);

  if (listen(sock, LISTEN_BACKLOG) == -1)
    handle_error("listen");
  printf("server is listening \n");
  client_addr_size = sizeof(client_addr);
  while(1) {
    int new_client_fd = accept(sock,NULL,NULL);
    if (new_client_fd == -1) {
      handle_error("accept");
    }
    int *pclient = malloc(sizeof(int));
    *pclient = new_client_fd;
    pthread_t thread_id;
    pthread_create(&thread_id, NULL, handle_client, pclient);
    pthread_detach(thread_id);

  }
    
  
  
  //Unix Sock setup
  //memset(&my_un_addr,0 ,sizeof(my_un_addr));
  //my_un_addr.sun_family = AF_UNIX;
  //strncpy(my_un_addr.sun_path, UNIX_SOCK_PATH, sizeof(my_un_addr.sun_path) - 1);
  
  return 0;
}
