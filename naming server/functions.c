#include "header.h"

Node *receiveNodeChain(int sock)
{
    Node *head = NULL;
    Node *current = NULL;

    	struct sockaddr_in addr;
    	socklen_t addr_len = sizeof(addr);
    
	// Now, let's log the action (get client's IP and port)
    	if (getpeername(sock, (struct sockaddr *)&addr, &addr_len) == -1) {
        perror("getpeername failed");
        return NULL;
    	}

    	// Extract the client IP address and port
    	char t_ip[INET_ADDRSTRLEN];
    	int t_port;
    	get_ip_and_port(&addr, t_ip, &t_port);

    while (1)
    {
        // Check for end of chain
        int marker;
        if (recv(sock, &marker, sizeof(int), 0) <= 0)
            return NULL;
        log_message(t_ip, t_port, "Receiving Node Chain:", "Received Marker");
        send(sock, "OK", 2, 0);
        log_message(t_ip, t_port, "Receiving Node Chain:", "Sent OK");

        if (marker == -1)
            break; // End of chain

        // Receive node data
        int name_len;
        if (recv(sock, &name_len, sizeof(int), 0) <= 0)
            return NULL;
        log_message(t_ip, t_port, "Receiving Node Chain:", "Received name_len");

        send(sock, "OK", 2, 0);
        log_message(t_ip, t_port, "Receiving Node Chain:", "Sent OK");


        char *name = malloc(name_len);
        if (recv(sock, name, name_len, 0) <= 0)
        {
            free(name);
            return NULL;
        }
        log_message(t_ip, t_port, "Receiving Node Chain- Received Name::", name);

        send(sock, "OK", 2, 0);
        log_message(t_ip, t_port, "Receiving Node Chain:", "Sent OK");


        NodeType type;
        Permissions permissions;
        if (recv(sock, &type, sizeof(NodeType), 0) <= 0)
        {
            free(name);
            return NULL;
        }
        log_message(t_ip, t_port, "Receiving Node Chain:", "Received NodeType");

        send(sock, "OK", 2, 0);
        log_message(t_ip, t_port, "Receiving Node Chain:", "Sent OK");


        if (recv(sock, &permissions, sizeof(Permissions), 0) <= 0)
        {
            free(name);
            return NULL;
        }
        log_message(t_ip, t_port, "Receiving Node Chain:", "Received Permissions");

        send(sock, "OK", 2, 0);
        log_message(t_ip, t_port, "Receiving Node Chain:", "Sent OK");


        int loc_len;
        if (recv(sock, &loc_len, sizeof(int), 0) <= 0)
        {
            free(name);
            return NULL;
        }
        log_message(t_ip, t_port, "Receiving Node Chain:", "Received loc_len");

        send(sock, "OK", 2, 0);
        log_message(t_ip, t_port, "Receiving Node Chain:", "Sent OK");


        char *dataLocation = malloc(loc_len);
        if (recv(sock, dataLocation, loc_len, 0) <= 0)
        {
            free(name);
            free(dataLocation);
            return NULL;
        }
        log_message(t_ip, t_port, "Receiving Node Chain- Received dataLoaction:", dataLocation);
        
        send(sock, "OK", 2, 0);
        log_message(t_ip, t_port, "Receiving Node Chain:", "Sent OK");


        // Create new node
        Node *newNode = createNode(name, type, permissions, dataLocation);
        free(name);
        free(dataLocation);

        // Check if node has children
        int has_children;
        if (recv(sock, &has_children, sizeof(int), 0) <= 0)
        {
            freeNode(newNode);
            return NULL;
        }
        log_message(t_ip, t_port, "Receiving Node Chain:", "Received has_children");

        send(sock, "OK", 2, 0);
        log_message(t_ip, t_port, "Receiving Node Chain:", "Sent OK");


        if (has_children)
        {
            // Create hash table for children
            newNode->children = createNodeTable();

            // Receive all hash table entries
            for (int i = 0; i < TABLE_SIZE; i++)
            {
                newNode->children->table[i] = receiveNodeChain(sock);

                // Set parent pointers for the chain
                Node *child = newNode->children->table[i];
                while (child != NULL)
                {
                    child->parent = newNode;
                    child = child->next;
                }
            }
        }

        // Add to chain
        if (head == NULL)
        {
            head = newNode;
            current = head;
        }
        else
        {
            current->next = newNode;
            current = newNode;
        }
    }

    return head;
}

void *ackListener(void *arg)
{
    int ns_sock, client_sock;
    struct sockaddr_in ns_addr, client_addr;
    char buffer[1024];
    socklen_t addr_len = sizeof(client_addr);
    char clientIP[INET_ADDRSTRLEN];
    int clientPort;

    // Create socket for receiving ACKs from the storage server
    ns_sock = socket(AF_INET, SOCK_STREAM, 0);
    if (ns_sock < 0)
    {
        perror("Socket creation failed");
        return NULL;
    }

    ns_addr.sin_family = AF_INET;
    ns_addr.sin_port = htons(ACK_PORT);
    ns_addr.sin_addr.s_addr = INADDR_ANY;

    if (bind(ns_sock, (struct sockaddr *)&ns_addr, sizeof(ns_addr)) < 0)
    {
        perror("Binding failed");
        close(ns_sock);
        return NULL;
    }

    if (listen(ns_sock, 5) < 0)
    {
        perror("Listen failed");
        close(ns_sock);
        return NULL;
    }

    printf("Naming Server is listening for ACKs on port %d...\n", ACK_PORT);
    log_message(NULL, 0 , "NM", "Naming Server is listening for ACKs on ACK_PORT");
    
    while (1)
    {
        client_sock = accept(ns_sock, (struct sockaddr *)&client_addr, &addr_len);
        if (client_sock < 0)
        {
            perror("Client accept failed");
            log_message(NULL, 0, "Client", "Accept Failed");
            continue;
        }
        char client_ip[INET_ADDRSTRLEN];
    	int client_port;
    	get_ip_and_port(&client_addr, client_ip, &client_port);
        memset(buffer, 0 , sizeof(buffer));
        // Receive ACK from the storage server
        ssize_t recv_size = recv(client_sock, buffer, sizeof(buffer) - 1, 0);
        log_message(client_ip, client_port, "Received ACK from with client IP and port by SS:", buffer);
        if (recv_size > 0)
        {
            buffer[recv_size] = '\0'; // Null-terminate the received string

            // Parse the acknowledgment message to extract the client IP and port
            if (sscanf(buffer,
                       "Acknowledgment from Storage Server:\nClient ID: %*d\nClient IP: %15s\nClient Port: %d",
                       clientIP, &clientPort) == 2)
            {
                printf("Received ACK: %s\n", buffer);
                printf("Extracted Client IP: %s, Client Port: %d\n", clientIP, clientPort);

                // Forward the acknowledgment to the correct client
                forwardAckToClient(clientIP, clientPort, buffer);
            }
            else
            {
                fprintf(stderr, "Failed to parse client details from acknowledgment: %s\n", buffer);
            }
        }
        else
        {
            perror("Failed to receive acknowledgment");
            log_message(NULL,0, "SS", "Failed To receive ACK");
        }

        // Close the client socket after processing
        shutdown(client_sock, SHUT_WR);
        close(client_sock);
    }

    close(ns_sock);
    return NULL;
}

void forwardAckToClient(const char *clientIP, int clientPort, const char *ack_message)
{
    int client_sock;
    struct sockaddr_in client_addr;

    // Setup client address based on parsed IP and port
    client_addr.sin_family = AF_INET;
    client_addr.sin_port = htons(ACK_RECEIVE_PORT);

    if (inet_pton(AF_INET, clientIP, &client_addr.sin_addr) <= 0)
    {
        fprintf(stderr, "Invalid client IP address: %s\n", clientIP);
        log_message(NULL, 0, "Client", "Invalid client IP address");
        return;
    }

    client_sock = socket(AF_INET, SOCK_STREAM, 0);
    if (client_sock < 0)
    {
        perror("Client socket creation failed");
        return;
    }

    // Connect to the client
    if (connect(client_sock, (struct sockaddr *)&client_addr, sizeof(client_addr)) < 0)
    {
        perror("Connection to client failed");
        close(client_sock);
        return;
    }

    // Send the acknowledgment to the client
    if (send(client_sock, ack_message, strlen(ack_message), 0) < 0)
    {
        perror("Failed to send acknowledgment to client");
    }
    else
    {
        log_message(clientIP, clientPort, "Client - Forwarded ACK to client:", ack_message);
        printf("Acknowledgment forwarded to client %s:%d\n", clientIP, clientPort);
    }

    close(client_sock);
}

void recursiveList(Node *node, const char *current_path, char *response, int *response_offset, size_t response_size)
{
    if (!node)
        return;

    // char full_path[1024];
    // Construct the path for the current node
    char new_path[1024];
    if (strcmp(current_path, "") == 0)
    {
        // If current_path is empty, use only the node's name
        snprintf(new_path, sizeof(new_path), "%s", node->name);
    }
    else
    {
        // Check if node->name causes duplication with current_path
        if (strstr(current_path, node->name) && strstr(current_path, node->name) + strlen(node->name) == current_path + strlen(current_path))
        {
            // If current_path already ends with node->name, don't append it
            snprintf(new_path, sizeof(new_path), "%s", current_path);
        }
        else
        {
            // Otherwise, append node->name to current_path
            snprintf(new_path, sizeof(new_path), "%s/%s", current_path, node->name);
        }
    }
    // Append current node's information to the response
    *response_offset += snprintf(response + *response_offset, response_size - *response_offset,
                                 "Path: %s, Type: %s\n",
                                 new_path,
                                 (node->type == FILE_NODE ? "File" : "Directory"));

    // If the node is a directory, traverse its children
    if (node->type == DIRECTORY_NODE)
    {
        NodeTable *children = node->children; // Directly use node->children without '&'
        for (int i = 0; i < TABLE_SIZE; i++)
        {
            Node *child_node = children->table[i];
            while (child_node)
            {
                recursiveList(child_node, new_path, response, response_offset, response_size);
                child_node = child_node->next;
            }
        }
    }
}

StorageServerList *findStorageServersByPath_List(StorageServerTable *table, const char *path)
{
    StorageServerList *matching_servers = NULL;
    StorageServerList *last_match = NULL;

    for (int i = 0; i < TABLE_SIZE; i++)
    {
        pthread_mutex_lock(&table->locks[i]);
        StorageServer *server = table->table[i];

        while (server)
        {
            if (server->active && server->root)
            {
                // Use searchPath to check if this server has the path
                Node *found_node = searchPath(server->root, path);
                if (found_node != NULL)
                {
                    // We found the path in this server, add to the list
                    StorageServerList *new_match = (StorageServerList *)malloc(sizeof(StorageServerList));
                    new_match->server = server;
                    new_match->next = NULL;

                    if (last_match)
                    {
                        last_match->next = new_match;
                    }
                    else
                    {
                        matching_servers = new_match;
                    }
                    last_match = new_match;
                }
            }
            server = server->next;
        }
        pthread_mutex_unlock(&table->locks[i]);
    }

    return matching_servers;
}

Node *findNode(Node *root, const char *path)
{
    if (!root || !path || strlen(path) == 0)
    {
        printf("Error: Invalid root or path.\n");
        log_message(NULL, 0, "FindNode", "Error: Invalid root or path.");
        return NULL;
    }

    // Handle root path case
    if (strcmp(path, "/") == 0)
    {
        return root;
    }

    // Tokenize the path using the path separator
    char *pathCopy = strdup(path); // Make a mutable copy of the path
    char *token = strtok(pathCopy, PATH_SEPARATOR);
    Node *current = root;

    while (token != NULL)
    {
        // Traverse the children of the current node
        NodeTable *childrenTable = current->children;
        if (!childrenTable)
        {
            printf("Error: Path component '%s' not found (no children).\n", token);
            log_message(NULL, 0, "FindNode", "Error: Path component not found (no children).");

            free(pathCopy);
            return NULL;
        }

        Node *child = NULL;
        for (int i = 0; i < TABLE_SIZE; i++)
        {
            child = childrenTable->table[i];
            while (child != NULL)
            {
                if (strcmp(child->name, token) == 0)
                {
                    break;
                }
                child = child->next;
            }
            if (child)
            {
                break;
            }
        }

        if (!child)
        {
            printf("Error: Path component '%s' not found.\n", token);
            log_message(NULL, 0, "FindNode", "Error: Path component not found (no children).");

            free(pathCopy);
            return NULL;
        }

        // Move to the next level
        current = child;
        token = strtok(NULL, PATH_SEPARATOR);
    }

    free(pathCopy);
    return current;
}

static unsigned int hashKey(const char *key)
{
    unsigned int hash = 0;
    while (*key)
    {
        hash = (hash * 31) + *key;
        key++;
    }
    return hash % TABLE_SIZE;
}

void copyDirectoryContents(Node *sourceDir, Node *destDir)
{
    if (!sourceDir || !destDir || sourceDir->type != DIRECTORY_NODE || destDir->type != DIRECTORY_NODE)
    {
        printf("Error: Invalid source or destination directory\n");
        
        return;
    }

    for (int i = 0; i < TABLE_SIZE; i++)
    {
        Node *child = sourceDir->children->table[i];
        while (child)
        {
            if (child->type == FILE_NODE)
            {
                // Copy file
                addFile(destDir, child->name, child->permissions, child->dataLocation);
            }
            else if (child->type == DIRECTORY_NODE)
            {
                // Create the new directory in the destination
                addDirectory(destDir, child->name, child->permissions);

                // Find the newly created directory in the destination
                Node *newDestDir = searchNode(destDir->children, child->name);

                // Recursively copy the contents of the directory
                copyDirectoryContents(child, newDestDir);
            }
            child = child->next;
        }
    }
}


void backup_data(StorageServerTable *server_table)
{
    if (!server_table)
        return;
    for (int i = 0; i < TABLE_SIZE; i++)
    {
        StorageServer *current = server_table->table[i];
        while (current)
        {
            printf("curcscs %s %d\n", current->root->name, current->id);
            pthread_mutex_lock(&current->lock);
            if (!current->ss_backup_1 || !current->ss_backup_1->active)
            {
                printf("empty\n");
                StorageServer *backup1 = NULL;
                int offset = 1;
                while (!backup1 && offset <= server_table->count)
                {
                    printf("offset %d \n", offset);
                    int backup_id = (current->id - offset + server_table->count) % server_table->count;
                    printf("backup_id%d \n", backup_id);
                    for (int j = 0; j < TABLE_SIZE; j++)
                    {
                        StorageServer *potential_backup = server_table->table[j];
                        if (current->ss_backup_2)
                        {
                            if (potential_backup != current->ss_backup_2)
                            {
                                while (potential_backup)
                                {
                                    if (potential_backup->id == backup_id && potential_backup->active)
                                    {
                                        printf("current %s %s\n", current->root->name, potential_backup->root->name);
                                        int check = take_backup(server_table, current, potential_backup);
                                        if (check)
                                        {
                                            printf("DONE\n");
                                            backup1 = potential_backup;
                                            break;
                                        }
                                    }
                                    potential_backup = potential_backup->next;
                                }
                                if (backup1)
                                    break;
                            }
                        }
                        else
                        {
                            while (potential_backup)
                            {
                                if (potential_backup->id == backup_id && potential_backup->active)
                                {
                                    printf("current %s %s\n", current->root->name, potential_backup->root->name);
                                    int check = take_backup(server_table, current, potential_backup);
                                    if (check)
                                    {
                                        backup1 = potential_backup;
                                        break;
                                    }
                                }
                                potential_backup = potential_backup->next;
                            }
                            if (backup1)
                                break;
                        }
                    }
                    offset++;
                }
                if (backup1)
                    current->ss_backup_1 = backup1;
            }
            if (!current->ss_backup_2 || !current->ss_backup_2->active)
            {
                StorageServer *backup2 = NULL;
                int offset = 1;

                while (!backup2 && offset <= server_table->count)
                {
                    int backup_id = (current->id - offset - 1 + server_table->count) % server_table->count;
                    for (int j = 0; j < TABLE_SIZE; j++)
                    {
                        StorageServer *potential_backup = server_table->table[j];
                        if (current->ss_backup_1)
                        {
                            if (potential_backup != current->ss_backup_1)
                            {
                                while (potential_backup)
                                {
                                    if (potential_backup->id == backup_id && potential_backup->active)
                                    {
                                        printf("current %s %s\n", current->root->name, potential_backup->root->name);
                                        int check = take_backup(server_table, current, potential_backup);
                                        if (check)
                                        {
                                            backup2 = potential_backup;
                                            break;
                                        }
                                    }
                                    potential_backup = potential_backup->next;
                                }
                                if (backup2)
                                    break;
                            }
                        }
                        else
                        {
                            while (potential_backup)
                            {
                                if (potential_backup->id == backup_id && potential_backup->active)
                                {
                                    printf("current %s %s\n", current->root->name, potential_backup->root->name);
                                    int check = take_backup(server_table, current, potential_backup);
                                    if (check)
                                    {
                                        backup2 = potential_backup;
                                        break;
                                    }
                                }
                                potential_backup = potential_backup->next;
                            }
                            if (backup2)
                                break;
                        }
                    }
                    offset++;
                }
                if (backup2)
                    current->ss_backup_2 = backup2;
            }
            pthread_mutex_unlock(&current->lock);
            current = current->next;
        }
    }
}

int take_backup(StorageServerTable *server_table, StorageServer *server, StorageServer *destination)
{
    char response[100001];
    char path[1024];
    snprintf(path, sizeof(path), "/backup_%d", server->id);
    snprintf(response, sizeof(response), "CREATE DIR 1 /backup_%d", server->id);
    send(destination->socket, response, strlen(response), 0);
    recv(destination->socket, response, sizeof(response), 0);
    printf("%s\n", response);
    if (strncmp(response, "CREATE DONE", 11) == 0)
    {
        printf("yeahhh\n");
        char *lastSlash = strrchr(path, '/');
        if (!lastSlash)
        {
            return 0;
        }
        *lastSlash = '\0';
        char *name = lastSlash + 1;
        Node *parentDir = searchPath(destination->root, path);
        *lastSlash = '/';
        if (!parentDir)
        {
            return 0;
        }
        NodeType typ = DIRECTORY_NODE;
        Node *newNode = createNode(name, typ, READ | WRITE, path);
        newNode->parent = parentDir;
        insertNode(parentDir->children, newNode);
        char dest_path[1024];
        snprintf(dest_path, sizeof(dest_path), "/backup_%d", server->id);
        snprintf(response, sizeof(response), "COPY / /backup_%d", server->id);
        send(server->socket, response, strlen(response), 0);
        recv(server->socket, response, sizeof(response), 0);
        char server_info[MAX_BUFFER_SIZE];
        printf("hiiek\n");
        snprintf(server_info, sizeof(server_info), "SOURCE SERVER_INFO %s %d", destination->ip, destination->client_port);
        send(server->socket, server_info, strlen(server_info), 0);
        recv(server->socket, response, sizeof(response), 0);
        printf("%s\n",response);
        if (strncmp(response, "COPY DONE", 9) == 0)
        {
            if (server->root->type == DIRECTORY_NODE)
            {
                printf("%s\n",dest_path);
                Node *destParentNode = findNode(destination->root, dest_path);
                if (!destParentNode || destParentNode->type != DIRECTORY_NODE)
                {
                    printf("Error: Destination path is not a valid directory\n");
                    return 0;
                }
                addDirectory(destParentNode, server->root->name, server->root->permissions);
                Node *newRootDir = searchNode(destParentNode->children, server->root->name);
                copyDirectoryContents(server->root, newRootDir);
                printf("Backup done\n");
            }
            else
            {
                Node *destParentNode = findNode(destination->root, dest_path);
                addFile(destParentNode, server->root->name, server->root->permissions, server->root->dataLocation);
            }
        }
    }
}

StorageServer *findStorageServerById(StorageServerTable *table, int id)
{
    for (int i = 0; i < TABLE_SIZE; i++)
    {
        pthread_mutex_lock(&table->locks[i]);
        StorageServer *server = table->table[i];
        while (server)
        {
            if (server->id == id)
            {
                pthread_mutex_unlock(&table->locks[i]);
                return server;
            }
            server = server->next;
        }
        pthread_mutex_unlock(&table->locks[i]);
    }
    return NULL;
}