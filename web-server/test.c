#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

#include "http.h"
#include "server.h"
#include "urlroutes.h"

#define PORT 5678
#define BACKLOG 10
#define BUFFER_SIZE 2048


Server *s;

Response *get_handler(Request *rq)
{
    char response[] = "<html><body><h1>Hello, World!</h1></body></html>";
    char response_len[10];
    sprintf(response_len, "%d", strlen(response));
    Response *rs = resp_create(rq);
    resp_set_status_code(rs, OK_SC);
    resp_add_header(rs, "Content-Type", "text/html");
    resp_add_header(rs, "Content-Length", response_len);

    // resp_add_header(rs, "Connection", "close");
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


void sigint_handler(int sig) {
    destroy_routes();
    server_stop(s);
    printf("Exiting\n");
    exit(0);
}

int setup_signal()
{
    struct sigaction sa = {0};

    sa.sa_handler = sigint_handler;  // Set the signal handler function
    sa.sa_flags = 0;                 // No flags
    sigemptyset(&sa.sa_mask);        // No signals blocked during handler execution

    // Register the signal handler for SIGINT
    if (sigaction(SIGINT, &sa, NULL) == -1) {
        perror("sigaction");
        return 1;
    }
}

int main()
{

    // setup_signal();

    RouteHandler rh = {
        "/index", {get_handler, NULL, NULL, NULL}
        
        };



    if (register_route_handlers(&rh, 1) == ERR_S)
        printf("err while regiser\n");
    else
        printf("All good\n");
    
    s = server_init("0.0.0.0", 6432);
    server_run(s);

    return 0;
}
