#include "../webserver.hpp"

void sendHeaders(std::map<int, ClientInfo>& map, int fd, ClientInfo &client)
{
    size_t remaining = client.headers.length() - client.resp_read;
    ssize_t bytes_sent = send(fd, client.headers.c_str() + client.resp_read, remaining, 0); 
    
    
    if (bytes_sent > 0)
    {
        client.resp_read += bytes_sent;
        client.cltime = time(0); 
    }
    else if (bytes_sent <= 0)
        closeClient(fd, map);
}

void sendBodyChunk(std::map<int, ClientInfo>& map, int fd, ClientInfo &client)
{    
    if (!client.file.is_open())
    {
        client.file.open(client.body_path.c_str(), std::ios::in | std::ios::binary);
        if (!client.file.is_open())
        {
            logError("Cannot find the file: " + client.body_path);
            closeClient(fd, map);
            return;
        }
    }
    char buffer[131072] = {0}; 
    client.file.read(buffer, sizeof(buffer));
    std::streamsize b_send = client.file.gcount();

    if (b_send > 0)
    {
        ssize_t b_sent = send(fd, buffer, b_send, 0); 
        if (b_sent > 0)
        {
            if (b_sent < b_send)
                client.file.seekg(b_sent - b_send, std::ios_base::cur);
            client.resp_read += b_sent;
            client.cltime = time(0); 
        }
        else if (b_sent <= 0)
        {
            logError("Failed sending piece of the file");
            client.file.close();
            closeClient(fd, map);
        }
    }
    else 
    {
        client.file.close();
        logClose("Task finished. Closing line for user ");
        closeClient(fd, map);
    }
}

void handleClientWrite(std::map<int, ClientInfo>& map, int fd)
{
    ClientInfo &client = map[fd];

    if (client.resp_read < client.headers.length())
        sendHeaders(map, fd, client);
    else if (!client.body_path.empty())
        sendBodyChunk(map, fd, client);
    else
        closeClient(fd, map);
}
