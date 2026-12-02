/****************Client program********************************/

/* client_tcp.c is on zeus.cs.txstate.edu
   open a window on zeus.
   use a port number between 10,000-15,000.
   compile:
   $gcc -o c client_tcp.c
   $./c eros.cs.txstate.edu 12000
*/
#include <stdlib.h>
#include <unistd.h>
#include <stdio.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <string.h>
#include <netdb.h>

/* constants for buffer sizes and field lengths */
#define NAME_LEN  12
#define BUF_SIZE  2048

/* command codes one byte sent to the server to identify the request */
#define CMD_ADD          1
#define CMD_DISPLAY_ID   2
#define CMD_DISPLAY_SCR  3
#define CMD_DISPLAY_ALL  4
#define CMD_DELETE       5
#define CMD_EXIT         6

/* receives a length-prefixed string from the server and prints it
   The server sends a 4-byte length first, then the message body, so we
   know exactly how many bytes to read regardless of message size */
static void recv_and_print(int sock) {
    uint32_t net_len;
    if (recv(sock, &net_len, sizeof(net_len), 0) <= 0) return;
    uint32_t len = ntohl(net_len);

    char *buf = malloc(len + 1);
    if (!buf) return;

    uint32_t received = 0;
    while (received < len) {
        int r = recv(sock, buf + received, len - received, 0);
        if (r <= 0) break;
        received += r;
    }
    buf[len] = '\0';
    printf("\nServer response:\n%s\n", buf);
    free(buf);
}

/* sends an add-student request to the server
   Name and score are collected once up front, ID prompt loops
   until the server confirms the ID is not already in use (status == 1) */
static void do_add(int sock) {
    uint32_t id, score, net_id, net_score;
    char fname[NAME_LEN], lname[NAME_LEN];

    /* status byte returned by server 1 = accepted, 0 = duplicate ID */
    uint8_t status;

    printf("Enter First Name (< 10 chars): ");
    scanf("%11s", fname);
    printf("Enter Last Name  (< 10 chars): ");
    scanf("%11s", lname);
    printf("Enter Score (0-100): ");
    scanf("%u", &score);

    /* loop re-prompts for ID only if server rejects it as a duplicate */
    do {
        printf("Enter Student ID (6 digits): ");
        scanf("%u", &id);

        /* send command code so server knows which handler to call */
        uint8_t cmd = CMD_ADD;
        send(sock, &cmd, sizeof(cmd), 0);

        /* htonl stands for "host to network long" and converts values from
           host byte order to network byte order */
        net_id    = htonl(id);
        net_score = htonl(score);
        send(sock, &net_id,    sizeof(net_id),    0);
        send(sock, fname,      NAME_LEN,          0);
        send(sock, lname,      NAME_LEN,          0);
        send(sock, &net_score, sizeof(net_score), 0);

        /* read status byte before the message string.
           0 means duplicate ID the loop will re-prompt for a new ID */
        recv(sock, &status, sizeof(status), 0);
        recv_and_print(sock);
    } while (status == 0);
}

/* sends a display-by-ID request and prints the server's response */
static void do_display_id(int sock) {
    uint32_t id, net_id;
    printf("Enter Student ID to display: ");
    scanf("%u", &id);

    uint8_t cmd = CMD_DISPLAY_ID;
    send(sock, &cmd, sizeof(cmd), 0);

    /* htons() converts the port/value from host byte order to network byte order */
    net_id = htonl(id);
    send(sock, &net_id, sizeof(net_id), 0);

    recv_and_print(sock);
}

/* sends a display-above-score request and prints the server's response */
static void do_display_score(int sock) {
    uint32_t score, net_score;
    printf("Show all students with score above: ");
    scanf("%u", &score);

    uint8_t cmd = CMD_DISPLAY_SCR;
    send(sock, &cmd, sizeof(cmd), 0);

    net_score = htonl(score);
    send(sock, &net_score, sizeof(net_score), 0);

    recv_and_print(sock);
}

/* sends a display-all request (no payload) and prints the server's response */
static void do_display_all(int sock) {
    uint8_t cmd = CMD_DISPLAY_ALL;
    send(sock, &cmd, sizeof(cmd), 0);
    recv_and_print(sock);
}

/* sends a delete-by-ID request and prints the server's response */
static void do_delete(int sock) {
    uint32_t id, net_id;
    printf("Enter Student ID to delete: ");
    scanf("%u", &id);

    uint8_t cmd = CMD_DELETE;
    send(sock, &cmd, sizeof(cmd), 0);

    net_id = htonl(id);
    send(sock, &net_id, sizeof(net_id), 0);

    recv_and_print(sock);
}

int main(int argc, char **argv){
    int clientSocket;
    char buffer[1024];
    struct sockaddr_in serverAddr;
    socklen_t addr_size;
    unsigned short port;
    struct hostent *hostnm;

    /*---- Create the socket. The three arguments are: ----*/
    /* 1) Internet domain 2) Stream socket 3) Default protocol (TCP in this case) */
    clientSocket = socket(PF_INET, SOCK_STREAM, 0);

    /*---- Configure settings of the server address struct ----*/
    /* Address family = Internet */
    serverAddr.sin_family = AF_INET;

    /* set port number */
    port = (unsigned short)atoi(argv[2]);

    /* htons() stands for "host to network short" and is used to convert the port number
       stored in the "port" variable from host byte order to network byte order, ensuring
       that data is not misinterpreted when sent over the network */
    serverAddr.sin_port = htons(port);

    /* Set IP address to localhost */
    hostnm = gethostbyname(argv[1]);

    /* This sets the serverAddr structure's sin_addr member to the host address provided
       by the hostnm->h_addr variable. The s_addr field contains the IP address of the
       host in network byte order, and the *((unsigned long *)hostnm->h_addr) expression
       casts the data to an unsigned long type. This ensures that the IP address taken
       from hostnm is formatted correctly for network communication */
    serverAddr.sin_addr.s_addr = *((unsigned long *)hostnm->h_addr);

    /* Set all bits of the padding field to 0. It is used to ensure that the serverAddr
       structure is correctly zero initialized before use, which is necessary for certain
       network operations. */
    memset(serverAddr.sin_zero, '\0', sizeof serverAddr.sin_zero);

    /*---- Connect the socket to the server using the address struct ----*/
    addr_size = sizeof serverAddr;
    connect(clientSocket, (struct sockaddr *) &serverAddr, addr_size);

    // communication starts from here

    /* menu loop — redisplays after every command until the user picks 6 (exit) */
    int choice;
    do {
        printf("\n╔══════════════════════════════════════╗\n");
        printf("║     Student Database – Main Menu     ║\n");
        printf("╠══════════════════════════════════════╣\n");
        printf("║ 1. Add student                       ║\n");
        printf("║ 2. Display student by ID             ║\n");
        printf("║ 3. Display students above score      ║\n");
        printf("║ 4. Display all students              ║\n");
        printf("║ 5. Delete student by ID              ║\n");
        printf("║ 6. Exit                              ║\n");
        printf("╚══════════════════════════════════════╝\n");
        printf("Enter choice: ");
        scanf("%d", &choice);

        switch (choice) {
            case 1: do_add(clientSocket);           break;
            case 2: do_display_id(clientSocket);    break;
            case 3: do_display_score(clientSocket); break;
            case 4: do_display_all(clientSocket);   break;
            case 5: do_delete(clientSocket);        break;
            case 6: {
                /* notify server so it can close its end cleanly */
                uint8_t cmd = CMD_EXIT;
                send(clientSocket, &cmd, sizeof(cmd), 0);
                printf("Goodbye!\n");
                break;
            }
            default:
                printf("Invalid choice, please try again.\n");
        }
    } while (choice != 6);

    close(clientSocket);

    return 0;
}