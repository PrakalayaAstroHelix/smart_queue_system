#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <winsock2.h>
#include <time.h>

#pragma comment(lib, "ws2_32.lib")

#define MAX 200
#define GAP_SECONDS 60

typedef struct {
    int regId;
    char name[50];
    int priority;       // 1 emergency, 2 senior, 3 normal
    int criticalness;   // only for emergency
    int serviceTime;    // only for non-emergency scheduling
    time_t addedTime;
} Customer;

Customer list[MAX];
int count = 0;
int nextRegId = 1;

void addCustomer(const char name[], int priority, int criticalness, int serviceTime)
{
    if (count >= MAX) return;

    list[count].regId = nextRegId++;
    strncpy(list[count].name, name, sizeof(list[count].name) - 1);
    list[count].name[sizeof(list[count].name) - 1] = '\0';
    list[count].priority = priority;
    list[count].criticalness = criticalness;
    list[count].serviceTime = serviceTime;
    list[count].addedTime = time(NULL);
    count++;
}

void deleteCustomer(int regId)
{
    for (int i = 0; i < count; i++)
    {
        if (list[i].regId == regId)
        {
            for (int j = i; j < count - 1; j++)
                list[j] = list[j + 1];
            count--;
            break;
        }
    }
}

void clearAll()
{
    count = 0;
    nextRegId = 1;
}

const char* getType(int priority)
{
    if (priority == 1) return "Emergency";
    if (priority == 2) return "Senior Citizen";
    return "Normal";
}

void formatDateTime(time_t t, char *out, size_t outSize)
{
    struct tm *tm_info = localtime(&t);
    strftime(out, outSize, "%d-%m-%Y %H:%M:%S", tm_info);
}

/* Emergency ordering:
   higher criticalness first, then FIFO */
int emergencyComesFirst(Customer a, Customer b)
{
    if (a.criticalness != b.criticalness)
        return a.criticalness > b.criticalness;
    return a.addedTime < b.addedTime;
}

/* Regular queue ordering:
   senior first, then normal
   FIFO within category */
int regularComesFirst(Customer a, Customer b)
{
    if (a.priority != b.priority)
        return a.priority < b.priority;  // 2 senior before 3 normal
    return a.addedTime < b.addedTime;
}

void buildEmergencyOrder(int order[], int *n)
{
    *n = 0;
    for (int i = 0; i < count; i++)
    {
        if (list[i].priority == 1)
            order[(*n)++] = i;
    }

    for (int i = 0; i < *n - 1; i++)
    {
        for (int j = i + 1; j < *n; j++)
        {
            if (!emergencyComesFirst(list[order[i]], list[order[j]]))
            {
                int temp = order[i];
                order[i] = order[j];
                order[j] = temp;
            }
        }
    }
}

void buildRegularOrder(int order[], int *n)
{
    *n = 0;
    for (int i = 0; i < count; i++)
    {
        if (list[i].priority != 1)
            order[(*n)++] = i;
    }

    for (int i = 0; i < *n - 1; i++)
    {
        for (int j = i + 1; j < *n; j++)
        {
            if (!regularComesFirst(list[order[i]], list[order[j]]))
            {
                int temp = order[i];
                order[i] = order[j];
                order[j] = temp;
            }
        }
    }
}

void buildPage(char *response)
{
    FILE *file = fopen("index.html", "r");
    char html[60000] = "";
    char line[1000];

    response[0] = '\0';

    if (file == NULL)
    {
        strcpy(response,
            "HTTP/1.1 500 Internal Server Error\r\n"
            "Content-Type: text/html\r\n\r\n"
            "<h1>index.html not found</h1>");
        return;
    }

    while (fgets(line, sizeof(line), file))
        strcat(html, line);

    fclose(file);

    char emergencyData[20000] = "";
    char regularData[30000] = "";

    int emergencyOrder[MAX], regularOrder[MAX];
    int ec = 0, rc = 0;

    buildEmergencyOrder(emergencyOrder, &ec);
    buildRegularOrder(regularOrder, &rc);

    // EMERGENCY QUEUE
    for (int i = 0; i < ec; i++)
    {
        Customer c = list[emergencyOrder[i]];
        char row[1000];

        sprintf(row,
            "<div class='emergency-card'>"
            "<b>Token %d</b> | %s | Criticalness %d "
            "<a href='/delete?id=%d'>Delete</a>"
            "</div>",
            i + 1, c.name, c.criticalness, c.regId);

        strcat(emergencyData, row);
    }

    // REGULAR QUEUE
    if (rc == 0)
    {
        strcat(regularData, "<div class='normal-card'>No regular patients in queue.</div>");
    }
    else
    {
        time_t now = time(NULL);
        time_t prevLeave = 0;

        for (int pos = 0; pos < rc; pos++)
        {
            Customer c = list[regularOrder[pos]];
            time_t arrivalTime;

            if (pos == 0)
                arrivalTime = (c.addedTime > now) ? c.addedTime : now;
            else
                arrivalTime = prevLeave + GAP_SECONDS;

            time_t leavingTime = arrivalTime + (time_t)c.serviceTime * 60;
            prevLeave = leavingTime;

            int estimatedWait = (int)((arrivalTime - c.addedTime) / 60);
            if (estimatedWait < 0) estimatedWait = 0;

            char addedStr[64], arrivalStr[64];
            char row[2500];
            char itemClass[50];

            formatDateTime(c.addedTime, addedStr, sizeof(addedStr));
            formatDateTime(arrivalTime, arrivalStr, sizeof(arrivalStr));

            if (c.priority == 2)
                strcpy(itemClass, "senior-card");
            else
                strcpy(itemClass, "normal-card");

            sprintf(row,
                "<div class='%s'>"
                "<b>Token %d</b> | %s | %s<br>"
                "<b>Entry Time:</b> %s<br>"
                "<b>Arrival Time:</b> %s<br>"
                "<b>Approximate Time Taken:</b> %d mins<br>"
                "<b>Estimated Waiting Time:</b> %d mins<br>"
                "<a href='/delete?id=%d'>Delete</a>"
                "</div>",
                itemClass,
                pos + 1,
                c.name,
                getType(c.priority),
                addedStr,
                arrivalStr,
                c.serviceTime,
                estimatedWait,
                c.regId
            );

            strcat(regularData, row);
        }
    }

    // Replace EMERGENCY_DATA placeholder
    char page1[60000] = "";
    char *pos = strstr(html, "<!-- EMERGENCY_DATA -->");

    if (pos)
    {
        *pos = '\0';
        strcat(page1, html);
        strcat(page1, emergencyData);
        strcat(page1, pos + strlen("<!-- EMERGENCY_DATA -->"));
    }
    else
    {
        strcpy(page1, html);
    }

    // Replace REGULAR_DATA placeholder
    char page2[60000] = "";
    pos = strstr(page1, "<!-- REGULAR_DATA -->");

    if (pos)
    {
        *pos = '\0';
        strcat(page2, page1);
        strcat(page2, regularData);
        strcat(page2, pos + strlen("<!-- REGULAR_DATA -->"));
    }
    else
    {
        strcpy(page2, page1);
    }

    strcpy(response, "HTTP/1.1 200 OK\r\nContent-Type: text/html\r\n\r\n");
    strcat(response, page2);
}

void sendCSS(SOCKET client_socket)
{
    FILE *file = fopen("style.css", "r");
    if (file == NULL)
    {
        char notFound[] = "HTTP/1.1 404 Not Found\r\n\r\nCSS file not found";
        send(client_socket, notFound, strlen(notFound), 0);
        return;
    }

    char css[20000] = "";
    char line[1000];

    while (fgets(line, sizeof(line), file))
        strcat(css, line);

    fclose(file);

    char response[22000] = "";
    strcat(response, "HTTP/1.1 200 OK\r\n");
    strcat(response, "Content-Type: text/css\r\n\r\n");
    strcat(response, css);

    send(client_socket, response, strlen(response), 0);
}

int main()
{
    WSADATA wsa;
    SOCKET server_fd, client_socket;
    struct sockaddr_in server, client;
    char buffer[30000];

    if (WSAStartup(MAKEWORD(2,2), &wsa) != 0)
    {
        printf("WSAStartup failed\n");
        return 1;
    }

    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd == INVALID_SOCKET)
    {
        printf("Socket creation failed\n");
        return 1;
    }

    server.sin_family = AF_INET;
    server.sin_addr.s_addr = INADDR_ANY;
    server.sin_port = htons(8080);

    if (bind(server_fd, (struct sockaddr *)&server, sizeof(server)) == SOCKET_ERROR)
    {
        printf("Bind failed\n");
        return 1;
    }

    if (listen(server_fd, 3) == SOCKET_ERROR)
    {
        printf("Listen failed\n");
        return 1;
    }

    printf("SMART QUEUE SERVER RUNNING\n");
    printf("Open: http://127.0.0.1:8080\n");

    int c = sizeof(struct sockaddr_in);

    while (1)
    {
        client_socket = accept(server_fd, (struct sockaddr *)&client, &c);

        if (client_socket == INVALID_SOCKET)
        {
            printf("Accept failed\n");
            continue;
        }

        int bytes = recv(client_socket, buffer, sizeof(buffer) - 1, 0);
        if (bytes <= 0)
        {
            closesocket(client_socket);
            continue;
        }

        buffer[bytes] = '\0';

        if (strncmp(buffer, "GET /style.css", 14) == 0)
        {
            sendCSS(client_socket);
            closesocket(client_socket);
            continue;
        }

        if (strncmp(buffer, "GET /clear", 10) == 0)
        {
            clearAll();
            char redirect[] =
                "HTTP/1.1 302 Found\r\n"
                "Location: /\r\n\r\n";
            send(client_socket, redirect, strlen(redirect), 0);
            closesocket(client_socket);
            continue;
        }

        if (strncmp(buffer, "GET /delete?id=", 15) == 0)
        {
            int id;
            sscanf(buffer, "GET /delete?id=%d", &id);
            deleteCustomer(id);
        }
        else if (strstr(buffer, "name="))
        {
            char name[50] = "";
            int priority = 3;
            int criticalness = 3;
            int serviceTime = 10;

            char *namePos = strstr(buffer, "name=");
            char *priorityPos = strstr(buffer, "priority=");
            char *criticalPos = strstr(buffer, "critical=");
            char *servicePos = strstr(buffer, "service=");

            if (namePos) sscanf(namePos, "name=%[^&]", name);
            if (priorityPos) sscanf(priorityPos, "priority=%d", &priority);
            if (criticalPos) sscanf(criticalPos, "critical=%d", &criticalness);
            if (servicePos) sscanf(servicePos, "service=%d", &serviceTime);

            if (priority != 1)
                criticalness = 0;

            addCustomer(name, priority, criticalness, serviceTime);

            char redirect[] =
                "HTTP/1.1 302 Found\r\n"
                "Location: /\r\n\r\n";
            send(client_socket, redirect, strlen(redirect), 0);
            closesocket(client_socket);
            continue;
        }

        char response[60000];
        buildPage(response);
        send(client_socket, response, strlen(response), 0);

        closesocket(client_socket);
    }

    closesocket(server_fd);
    WSACleanup();
    return 0;
}