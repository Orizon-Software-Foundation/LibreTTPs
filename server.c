#include <arpa/inet.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

int PORT;
#define BUFFER_SIZE 2048

//determine the MIME based on the file extension. you can tell if you arent blind.
const char* get_mime_type(const char *filename) { //filename, being the little filename that you input into the url box after the url/domain name
    const char *ext = strrchr(filename, '.');
    if (ext != NULL) {
        if (strcmp(ext, ".html") == 0 || strcmp(ext, ".htm") == 0) {
            return "text/html";
        }
        else if (strcmp(ext, ".css") == 0) {
            return "text/css";
        }
        else if (strcmp(ext, ".js") == 0) {
            return "application/js";
        }
        else if (strcmp(ext, ".png") == 0) {
            return "image/png";
        }
        else if (strcmp(ext, ".jpg") == 0 || strcmp(ext, ".jpeg") == 0) {
            return "image/jpeg";
        }
        else if (strcmp(ext, ".gif") == 0) {
            return "image/gif";
        }
        else if (strcmp(ext, ".txt") == 0) {
            return "text/plain";
        }
    }
    return NULL;
}

int send_file(int client_socket, const char *file_path){

    FILE *file = fopen(file_path, "r");
    
    //without this, the program commits segfaulticide when it cant find the file. 
    if (file == NULL) {
        perror("Failed to open file!");
        return 0;
    }


    char buffer[BUFFER_SIZE];
    size_t bytes_read;

    char http_header[256];

    snprintf(http_header, sizeof(http_header), //location to put the header, then the size of the header

    "HTTP/1.1 200 OK\r\n" //200 OK meaning that the connection has been established with no issues (calm down firefox-chan)
    "server: LibreTTP(s)\r\n"
    "Content-Type: %s; charset=utf-8\r\n" //Content type, along with the character setting

    "\r\n", //Another needed space (http is very picky about its spaces and newlines)

    get_mime_type(file_path)); //fills in the "%s" with the content type detected from get_mime_type();

    send(client_socket, http_header, strlen(http_header), 0); //send to the client socket the http header content, and the length of the header.

    while ((bytes_read = fread(buffer, 1, BUFFER_SIZE, file)) > 0){
        send(client_socket, buffer, bytes_read, 0);
    }
    fclose(file);
    return 1;

}

int main() {

    int server_socket, client_socket;
    struct sockaddr_in server_addr = {0};
    struct sockaddr_in client_addr = {0};
    socklen_t client_len = sizeof(client_addr);

    //ideally the web server would read from a conf file like nginx and apache, but for now this will be adequate.
    printf("port?: "); //ask the user for the port like a divorced FBI detective. must be before port binding and everything else.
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

ssize_t received = recv(client_socket, request,
                        sizeof(request) - 1, 0);

if (received <= 0) {
    close(client_socket);
    continue;
}

request[received] = '\0';

char method[16];
char path[256];
char version[16];

if (sscanf(request, "%15s %255s %15s", method, path, version) != 3) {
    close(client_socket);
    continue;
}

if(client_socket < 0){
        perror("Failed to accept!");
        continue;
}
        
printf("Client connected successfully!\n");

if (strcmp(path, "/") == 0) {

    if (send_file(client_socket, "index.html") == 0) { //if index.html is not found, drop down to the next if, and if index.htm isnt found, return a 404

        if (send_file(client_socket, "index.htm") == 0) {
            send(client_socket, "HTTP/1.1 404 Not Found\r\n\r\n", 26, 0);
            //TODO: add more support for other filetypes (yay more if statements), and a custom 404 page.
        }

    }
}
 
else {
    const char *filename = path + 1; //adds one character position to path, removing the "/" infront of the filename

//reject directoy traversal attempts like a pathetic fly in an electric fly swatter
    if (strstr(filename, "..") != NULL) {
        send(client_socket,
             "HTTP/1.1 403 Forbidden\r\n\r\n", 26, 0); //fuck you attacker, its forbidden, go away.
    }

    else {
        send_file(client_socket, filename);
    }
}


close(client_socket);
printf("Client disconnected.\n");

    }
}
