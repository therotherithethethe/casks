#include <sqlite3.h>
#include <unistd.h>
#include <netinet/in.h>
#include <asm-generic/socket.h>
#include <stdlib.h>
#include <errno.h>
#include <stdio.h>
#include <sys/socket.h>
#include <string.h>

#define PORT 42067

void client_process(const int fd);

sqlite3 *db;
char *err_msg;

void segr() {
    fprintf(stderr, "-------------------------------\n");
}

void error(const char *txt) {
    fprintf(stderr, "[ERROR] %d: %s. %s.\n", errno, txt, strerror(errno));
    exit(EXIT_FAILURE);
}

sqlite3 *init_db(char **err_msg) {
    sqlite3 *db;
    *err_msg = 0;
    int rc = sqlite3_open("tasks.db", &db);

    if (rc != SQLITE_OK) {
      fprintf(stderr, "Cannot open database: %s\n", sqlite3_errmsg(db));
      sqlite3_close(db);
      exit(EXIT_FAILURE);
    }

    char *sql = "CREATE TABLE IF NOT EXISTS tasks ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "name TEXT NOT NULL,"
        "description TEXT,"
        "isFinished INTEGER NOT NULL DEFAULT 0,"
        "createdAt INTEGER NOT NULL DEFAULT (strftime('%s','now')),"
        "modifiedAt INTEGER);";

    rc = sqlite3_exec(db, sql, NULL, NULL, err_msg);

    if (rc != SQLITE_OK) {
        fprintf(stderr, "SQL error: %d, %s\n", rc, *err_msg);
        sqlite3_free(*err_msg);
        error("sqlite3 creating table");
    } else {
        fprintf(stdout, "Table created and data inserted successfully\n");
    }
    return db;
}

int init_tcp() {
    
    int tcp = socket(AF_INET, SOCK_STREAM, 0);
    if(tcp == -1) {
        error("tcp");
    }
    
    int reuse_addr_val = 1;
    if (setsockopt(tcp, SOL_SOCKET, SO_REUSEADDR, &reuse_addr_val, sizeof(reuse_addr_val)) == -1) {
        error("setsockopt reuseaddr");
    }

    int reuse_port_val = 1;
    if (setsockopt(tcp, SOL_SOCKET, SO_REUSEPORT, &reuse_port_val, sizeof(reuse_port_val)) == -1) {
        error("setsockopt reuseaddr");
    }

    struct sockaddr_in tcp_addr = {
        .sin_family = AF_INET,
        .sin_addr = {.s_addr = INADDR_ANY},
        .sin_port = htons(PORT),
    };

    if(bind(tcp, (void*)&tcp_addr, sizeof(tcp_addr)) == -1) {
        error("binding tcp");
    }
    
    if(listen(tcp, 1024) == -1) {
        error("listen tcp");
    }
    return tcp;
}

int main(void) {
    int tcp = init_tcp();

    db = init_db(&err_msg);

    segr();
    fprintf(stderr, "Initing done good. Listening clients\n");
    segr();

    struct sockaddr_in client_addr = {0};
    socklen_t client_addr_len = sizeof(client_addr);
    int client_fd;
    for(;;) {
        if((client_fd = accept(tcp, (void *)&client_addr, &client_addr_len)) == -1) {
            error("accept client");
        }
        client_process(client_fd);
        close(client_fd);
    }
    sqlite3_close(db);
    close(tcp);
    return 0;
}

typedef enum {
    NONE,
    GET,
    POST,
    DELETE,
    PUT
} HttpMethod;

void client_process(const int fd) {
    char buf[101] = {0};
    read(fd, buf, 100);
    printf("%s\n", buf);
    segr();

    size_t i;
    for(i = 0; i < 101; ++i) {
        if(buf[i] == ' ') break;
    }
    if(i == 101) {
        error("Too many bytes in header.");
    }

    char *body;
    HttpMethod method = NONE;
    if(strncmp(buf, "GET", 3) == 0) {
        method = GET;
    }
    else if (strncmp(buf, "POST", 4) == 0) {
        method = POST;
    }
    else if (strncmp(buf, "DELETE", 7) == 0) {
        method = DELETE;
    }
    else if (strncmp(buf, "PUT", 3) == 0) {
        method = PUT;
    }
    else {
        error("can't parse http method.");
    }
    
    if(buf[++i] != '/') {
        char msg[100] = {0};
        sprintf(msg, "Unexpected character %c. Expected /\n", buf[i]);
        error(msg);

    }
    size_t target_len = 0;
    for(++i; i < 101; ++i, ++target_len) {
        if(buf[i] == ' ') break;
    }

    if(i == 101) {
        error("Too many bytes in header");
    }
    else if (strncmp(&buf[i] - target_len, "tasks", 5) == 0 && method == GET) {
        body = "i guess you wanna tasks";

    }
    else if (strncmp(&buf[i] - target_len, "tasks", 5) == 0 && method == POST) {
        body = "i guess you wanna tasks";

    }
    
    
    if(dprintf(fd,
            "HTTP/1.1 200 OK\r\n"
            "Content-Length: %lu\r\n"
            "Content-Type: text/plain\r\n"
            "\r\n"
            "%s\n",
            strlen(body) + 1, body) < 0)
    {
        error("printing to client");
    }
    fflush(NULL);
}
