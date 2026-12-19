#include <arpa/inet.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

int PORT;
#define BUFFER_SIZE 1024

void send_html(int client_socket, const char *file_path){

    FILE *html_file = fopen(file_path, "r");

    char buffer[BUFFER_SIZE];
    size_t bytes_read;

    char *http_header = "HTTP/1.1 200 OK\r\nContent-Type: text/html\r\n\r\n"; //tell the browser to calm down like an angry girlfriend
    send(client_socket, http_header, strlen(http_header), 0);

    while ((bytes_read = fread(buffer, 1, BUFFER_SIZE, html_file)) > 0){
        send(client_socket, buffer, bytes_read, 0);
    }
    fclose(html_file);

}

int main() {
    int server_socket, client_socket;
    struct sockaddr_in server_addr = {0};
    struct sockaddr_in client_addr = {0};
    socklen_t client_len = sizeof(client_addr);

    //ideally the web server would read from a conf file like nginx and apache, but for now this will be adequate.
    printf("port?: "); //must be before port binding and allat
    if (scanf("%d", &PORT) != 1 || PORT < 1 || PORT > 65535) {
        fprintf(stderr, "Invalid port!\n");
        return EXIT_FAILURE;
    }

    server_socket = socket(AF_INET, SOCK_STREAM, 0);
    
    if (server_socket == -1){
        perror("Failed to create socket!");
        exit(EXIT_FAILURE);
    }

    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(PORT);

    if (bind(server_socket, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0){
        perror("Failed to bind!");
        close(server_socket);
        exit(EXIT_FAILURE);
    }

    if (listen(server_socket, 5) < 0){
        perror("Failed to listen! I am deaf!");
        close(server_socket);
        exit(EXIT_FAILURE);
    }


    printf("Listening for clients on port %d...\n", PORT);

    while(1){
        client_socket = accept(server_socket, (struct sockaddr *)&client_addr, &client_len);
        char request[BUFFER_SIZE];
        recv(client_socket, request, sizeof(request) - 1, 0); //perry important

        if(client_socket < 0){
            perror("Failed to accept!");
            continue;
        }
        
        printf("Client connected successfully!\n");
        send_html(client_socket, "index.html");
        close(client_socket);
        printf("Client disconnected.\n");
    }
}
