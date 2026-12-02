/***************Server program**************************/

/* server_tcp.c is on eros.cs.txstate.edu
   open a window on eros.
   use a port number between 10,000-15,000.
   compile and run the server program first:
   $gcc -o s server_tcp.c
   $./s 12000
*/

#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <string.h>

/* database filename and size/length constants */
#define DB_FILE  "students.txt"
#define BUF_SIZE 2048
#define NAME_LEN 12

/* command codes matching the client server reads one byte to decide
   which operation the client is requesting */
#define CMD_ADD          1
#define CMD_DISPLAY_ID   2
#define CMD_DISPLAY_SCR  3
#define CMD_DISPLAY_ALL  4
#define CMD_DELETE       5
#define CMD_EXIT         6

/* student record struct holds one row of the database in memory */
typedef struct {
    uint32_t id;
    char     fname[NAME_LEN];
    char     lname[NAME_LEN];
    uint32_t score;
} Student;

/* sends a null-terminated string to the client preceded by a 4-byte
   length field in network byte order, so the client knows how many bytes
   to read for variable-length responses (e.g. display_all). */
static void send_string(int sock, const char *s) {
    uint32_t len = htonl((uint32_t)strlen(s) + 1);
    send(sock, &len, sizeof(len), 0);
    send(sock, s, ntohl(len), 0);
}

/* appends one student record to the flat text database file */
static void db_add(Student *st) {
    FILE *f = fopen(DB_FILE, "a");
    if (!f) { perror("fopen"); return; }
    fprintf(f, "%u %s %s %u\n", st->id, st->fname, st->lname, st->score);
    fclose(f);
}

/* loads all records from the database into a malloc'd array.
   Caller is responsible for freeing the returned pointer. */
static Student *db_load(int *count) {
    *count = 0;
    FILE *f = fopen(DB_FILE, "r");
    if (!f) return NULL;

    /* count lines first so we know how much memory to allocate */
    int lines = 0;
    char line[256];
    while (fgets(line, sizeof(line), f)) lines++;
    rewind(f);

    Student *arr = malloc(lines * sizeof(Student));
    if (!arr) { fclose(f); return NULL; }

    int i = 0;
    while (fscanf(f, "%u %11s %11s %u",
                  &arr[i].id, arr[i].fname, arr[i].lname, &arr[i].score) == 4) {
        i++;
    }
    fclose(f);
    *count = i;
    return arr;
}

/* overwrites the database file with the given array used after
   a delete to write back all records except the removed one */
static void db_save(Student *arr, int count) {
    FILE *f = fopen(DB_FILE, "w");
    if (!f) { perror("fopen"); return; }
    for (int i = 0; i < count; i++)
        fprintf(f, "%u %s %s %u\n",
                arr[i].id, arr[i].fname, arr[i].lname, arr[i].score);
    fclose(f);
}

/* handles CMD_ADD receives the new student's fields from the client,
   checks the database for a duplicate ID, and either rejects or inserts.
   Sends a status byte (1=ok, 0=duplicate) followed by a message string. */
static void handle_add(int sock) {
    Student st;
    uint32_t net_id, net_score;

    /* status byte 1 sent back if ID is unique, 0 if duplicate */
    uint8_t status;

    recv(sock, &net_id,    sizeof(net_id),    0);
    recv(sock, st.fname,   NAME_LEN,          0);
    recv(sock, st.lname,   NAME_LEN,          0);
    recv(sock, &net_score, sizeof(net_score), 0);

    /* ntohl() converts from network byte order back to host byte order */
    st.id    = ntohl(net_id);
    st.score = ntohl(net_score);

    /* scan the database to check whether this ID already exists */
    int count;
    Student *arr = db_load(&count);
    int duplicate = 0;
    for (int i = 0; i < count; i++) {
        if (arr[i].id == st.id) { duplicate = 1; break; }
    }
    free(arr);

    /* reject with status=0 if duplicate, otherwise insert with status=1 */
    if (duplicate) {
        printf("[ADD] Rejected duplicate ID=%u\n", st.id);
        status = 0;
        send(sock, &status, sizeof(status), 0);
        send_string(sock, "Error: ID already in use. Please enter a different ID.");
    } else {
        printf("[ADD] ID=%u  Name=%s %s  Score=%u\n",
               st.id, st.fname, st.lname, st.score);
        db_add(&st);
        status = 1;
        send(sock, &status, sizeof(status), 0);
        send_string(sock, "Student added successfully.");
    }
}

/* handles CMD_DISPLAY_ID receives a student ID from the client
   and sends back that student's full record, or a not-found message */
static void handle_display_id(int sock) {
    uint32_t net_id;
    recv(sock, &net_id, sizeof(net_id), 0);
    uint32_t target = ntohl(net_id);
    printf("[DISPLAY_ID] Looking for ID=%u\n", target);

    int count;
    Student *arr = db_load(&count);

    char buf[BUF_SIZE] = "";
    for (int i = 0; i < count; i++) {
        if (arr[i].id == target) {
            snprintf(buf, sizeof(buf),
                     "ID: %u | Name: %s %s | Score: %u",
                     arr[i].id, arr[i].fname, arr[i].lname, arr[i].score);
            break;
        }
    }
    if (buf[0] == '\0')
        snprintf(buf, sizeof(buf), "No student found with ID %u.", target);

    free(arr);
    send_string(sock, buf);
}

/* handles CMD_DISPLAY_SCR receives a score threshold from the client
   and sends back all students whose scores are strictly above it */
static void handle_display_score(int sock) {
    uint32_t net_score;
    recv(sock, &net_score, sizeof(net_score), 0);
    uint32_t threshold = ntohl(net_score);
    printf("[DISPLAY_SCORE] Score above %u\n", threshold);

    int count;
    Student *arr = db_load(&count);

    char buf[BUF_SIZE] = "";
    int found = 0;
    for (int i = 0; i < count; i++) {
        if (arr[i].score > threshold) {
            char line[128];
            snprintf(line, sizeof(line),
                     "ID: %u | Name: %s %s | Score: %u\n",
                     arr[i].id, arr[i].fname, arr[i].lname, arr[i].score);
            strncat(buf, line, sizeof(buf) - strlen(buf) - 1);
            found++;
        }
    }
    if (!found)
        snprintf(buf, sizeof(buf),
                 "No students found with score above %u.", threshold);

    free(arr);
    send_string(sock, buf);
}

/* handles CMD_DISPLAY_ALL sends every record in the database
   to the client, or a message if the database is empty */
static void handle_display_all(int sock) {
    printf("[DISPLAY_ALL]\n");

    int count;
    Student *arr = db_load(&count);

    char buf[BUF_SIZE] = "";
    if (!count) {
        snprintf(buf, sizeof(buf), "Database is empty.");
    } else {
        for (int i = 0; i < count; i++) {
            char line[128];
            snprintf(line, sizeof(line),
                     "ID: %u | Name: %s %s | Score: %u\n",
                     arr[i].id, arr[i].fname, arr[i].lname, arr[i].score);
            strncat(buf, line, sizeof(buf) - strlen(buf) - 1);
        }
    }
    free(arr);
    send_string(sock, buf);
}

/* handles CMD_DELETE receives an ID from the client, removes the
   matching record from the database, and sends a confirmation or not-found message */
static void handle_delete(int sock) {
    uint32_t net_id;
    recv(sock, &net_id, sizeof(net_id), 0);
    uint32_t target = ntohl(net_id);
    printf("[DELETE] ID=%u\n", target);

    int count;
    Student *arr = db_load(&count);

    int found = 0;
    Student *new_arr = malloc(count * sizeof(Student));
    int new_count = 0;
    for (int i = 0; i < count; i++) {
        if (arr[i].id == target) { found = 1; continue; }
        new_arr[new_count++] = arr[i];
    }
    if (found) db_save(new_arr, new_count);

    free(arr);
    free(new_arr);

    char buf[128];
    if (found)
        snprintf(buf, sizeof(buf), "Student with ID %u deleted.", target);
    else
        snprintf(buf, sizeof(buf), "No student found with ID %u.", target);
    send_string(sock, buf);
}

int main(int argc, char **argv){
    int welcomeSocket, newSocket;
    char buffer[1024];
    /* sockaddr_in is an IPv4-specific address structure used for storing internet addresses. */
    struct sockaddr_in serverAddr;
    /* sockaddr_storage is a generic address structure used for storing addresses of various
       types, such as IPv4 and IPv6. */
    struct sockaddr_storage serverStorage;
    socklen_t addr_size;
    unsigned short port; /* port server binds to */

    /*---- Create the socket. The three arguments are: ----*/
    /* 1) Internet domain 2) Stream socket 3) Default protocol (TCP in this case) */
    welcomeSocket = socket(PF_INET, SOCK_STREAM, 0);

    /*---- Configure settings of the server address struct ----*/
    /* Address family = Internet */
    serverAddr.sin_family = AF_INET;

    /* Set port number, using htons function to use proper byte order */
    port = (unsigned short) atoi(argv[1]);
    serverAddr.sin_port = htons(port);

    /* Set IP address to localhost */
    serverAddr.sin_addr.s_addr = INADDR_ANY;

    /* Set all bits of the padding field to 0 */
    memset(serverAddr.sin_zero, '\0', sizeof serverAddr.sin_zero);

    /*---- Bind the address struct to the socket ----*/
    bind(welcomeSocket, (struct sockaddr *) &serverAddr, sizeof(serverAddr));

    /*---- Listen on the socket, with 5 max connection requests queued ----*/
    if(listen(welcomeSocket,5)==0)
        printf("Listening\n");
    else
        printf("Error\n");

    /*---- Accept call creates a new socket for the incoming connection ----*/
    addr_size = sizeof serverStorage;

    /* outer loop keeps the server running across multiple client sessions */
    while (1) {
        newSocket = accept(welcomeSocket, (struct sockaddr *) &serverStorage, &addr_size);
        printf("Client connected.\n");

        // communication starts from here

        /* inner loop reads one command byte per iteration and dispatches
           to the appropriate handler until the client sends CMD_EXIT */
        uint8_t cmd;
        while (recv(newSocket, &cmd, sizeof(cmd), 0) > 0) {
            if (cmd == CMD_EXIT) {
                printf("Client requested exit.\n");
                break;
            }
            switch (cmd) {
                case CMD_ADD:         handle_add(newSocket);           break;
                case CMD_DISPLAY_ID:  handle_display_id(newSocket);    break;
                case CMD_DISPLAY_SCR: handle_display_score(newSocket); break;
                case CMD_DISPLAY_ALL: handle_display_all(newSocket);   break;
                case CMD_DELETE:      handle_delete(newSocket);        break;
                default:
                    printf("Unknown command %u\n", cmd);
            }
        }

        close(newSocket);
        printf("Client disconnected.\n");
    }

    close(welcomeSocket);

    return 0;
}