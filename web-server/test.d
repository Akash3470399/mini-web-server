#include <stdio.h>
#include <string.h>

#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

#include "http.h"
#include "urlroutes.h"

#define PORT 5678
#define BACKLOG 10
#define BUFFER_SIZE 2048

Response *get_handler(Request *rq)
{
    char response[] = "<html><body><h1>Hello, World!</h1></body></html>";
    Response *rs = resp_create(rq);
    resp_set_status_code(rs, OK_SC);
    resp_add_header(rs, "Content-Type", "text/html");
    resp_add_header(rs, "Connection", "close");
    Buffer *b = buffer_new(64);
    buffer_append(b, response, strlen(response));
    resp_set_body(rs, b);
    return rs;
}

void handle_request1(int client_sock)
{
    printf("phase 1\n");
    char buffer[BUFFER_SIZE] = {0};

    // Read the request
    int rb = read(client_sock, buffer, sizeof(buffer) - 1);
    printf("rb %d data %s\n", rb, buffer);
    Buffer *b = buffer_new(rb + 10);
    if(!b)
    {
        printf("empty buffer\n");
    }
    printf("rb1 %d\n", buffer_datasize(b));
    int r = buffer_append(b, buffer, rb);
    if(r == -1)
    {
        printf("-1 from append\n");
    }
    printf("rb2\n");
    r |= buffer_seek(b, 0, Start_P);
    Request *rq = parse_request(b);
    printf("rb3\n");
    if (!rq)
    {
        printf("err while req parseing\n");
        return;
    }
    printf("phase 2\n");


    Response *rp = handle_request(rq);
    
    if (!rp)
    {
        printf("err while reading response");
        return;
    }
    buffer_destroy(b);
    printf("phase 3\n");

    b = serialize_response(rp);
    if (!b)
    {
        printf("err while resp buffer creation");
        return;
    }


    free_request(rq);
    free_response(rp);
    // Print the HTTP request to the console (optional)
    printf("Sending response\n");
    unsigned char resp[2048] = {0};
    buffer_seek(b, 0, Start_P);
    rb = buffer_datasize(b);
    buffer_read(b, resp, rb);
    
    buffer_destroy(b);
    // Send HTTP response header

    write(client_sock, resp, rb);

    // Close the client socket
    close(client_sock);
}

int main()
{
    int server_sock, client_sock;
    struct sockaddr_in server_addr, client_addr;
    socklen_t client_len = sizeof(client_addr);

    // Create a TCP socket
    server_sock = socket(AF_INET, SOCK_STREAM, 0);
    if (server_sock < 0)
    {
        perror("Socket creation failed");
        exit(EXIT_FAILURE);
    }

    // Set up the server address
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(PORT);

    // Bind the socket to the specified IP and port
    if (bind(server_sock, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0)
    {
        perror("Bind failed");
        close(server_sock);
        exit(EXIT_FAILURE);
    }

    // Listen for incoming connections
    if (listen(server_sock, BACKLOG) < 0)
    {
        perror("Listen failed");
        close(server_sock);
        exit(EXIT_FAILURE);
    }

    printf("Server listening on port %d...\n", PORT);

    RouteHandler rh = {
        "/index", {get_handler, NULL, NULL, NULL}};
    if (register_route_handlers(&rh, 1) == ERR_S)
    {
        printf("err while regiser\n");
        close(server_sock);
    }
    else
        printf("All good\n");

    while (1)
    {
        // Accept incoming client connection
        client_sock = accept(server_sock, (struct sockaddr *)&client_addr, &client_len);
        if (client_sock < 0)
        {
            perror("Accept failed");
            continue;
        }


        // Handle the request
        handle_request1(client_sock);
    }

    // Close the server socket (this line is never reached in this simple server)
    close(server_sock);
    return 0;
}
