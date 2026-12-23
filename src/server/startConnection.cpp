#include "../webserver.hpp"

bool nonblocking(int fd)
{
    if(fcntl(fd, F_SETFL, O_NONBLOCK) == -1)
        return false;
    return true;
}


void checkTimeouts(std::map<int, ClientInfo>& map, int fdepoll, std::map<int, int>& cgiToClient)
{
    std::map<int, ClientInfo>::iterator it = map.begin();
    while (it != map.end())
    {
        if (it->second.is_cgi_running && it->second.cgi.checkTimeout())
        {
            handleCGITimeout(it, fdepoll, cgiToClient, map);
            continue;
        }
        if (time(NULL) - it->second.cltime > 60)
        {
            logWarning("⏳ User was silent too long");
            closeClient(it->first, map);
        }
            it++;
    }
    g_sessionManager.cleanup();
}

void handleNewConnection(std::map<int, ClientInfo>& map, int fdepoll, int fd, const std::vector<Server*>& candidates)
{
    while(1)
    {
        int client_fd = accept(fd, NULL, NULL);
        if (client_fd < 0)
            break;
        log("New user arrived");
        if (!nonblocking(client_fd))
        {
            logError("Failed to set non-blocking on new client");
            close(client_fd);
            continue;
        }
        struct epoll_event newcl;
        newcl.data.fd = client_fd;
        newcl.events = EPOLLIN;
        epoll_ctl(fdepoll, EPOLL_CTL_ADD, client_fd, &newcl);

        ClientInfo client;
        client.candidates = candidates;
        client.selected = NULL;
        client.cltime = time(0);
        map[client_fd] = client;
    }
}



void startConnection(ListenFdMap &listenFdToServers, int fdepoll)
{
    std::map<int , ClientInfo> map;
    std::map<int, int> cgiToClient; 
    int waitepoll;
    while (g_server_running)
    {
        struct epoll_event events[12];
        waitepoll = epoll_wait(fdepoll, events, 12, 5000);
        if (waitepoll == -1) 
        {
            if(errno == EINTR) continue;
            else
            {
                cleanupAndExit(map, fdepoll, listenFdToServers);
                throw std::runtime_error("EPOLL_WAIT error");
            }
        }
        for (int i = 0; i < waitepoll; ++i)
        {
            ListenFdMap::iterator tmp = listenFdToServers.find(events[i].data.fd);
            if (tmp != listenFdToServers.end())
                handleNewConnection(map, fdepoll, events[i].data.fd, tmp->second);
            else 
            {
                if (cgiToClient.find(events[i].data.fd) != cgiToClient.end())
                    processCgiEvent(events[i].data.fd, events[i].events, cgiToClient, map, fdepoll);
                else if (events[i].events & EPOLLIN)
                    handleClientRead(map, fdepoll, events[i].data.fd, cgiToClient);
                else if ((events[i].events & EPOLLOUT) && map.find(events[i].data.fd) != map.end())
                    handleClientWrite(map, events[i].data.fd);
            }
        }
        checkTimeouts(map, fdepoll, cgiToClient);
    }
    cleanupAndExit(map, fdepoll, listenFdToServers);
    logSuccess("System shut down cleanly. Goodbye! 👋");
}

void closeListenSockets(ListenFdMap &listenFdToServers, std::string message, int fd, int fdepoll)
{
    close(fd);
    close(fdepoll);
    for (ListenFdMap::iterator it = listenFdToServers.begin(); it != listenFdToServers.end(); ++it)
        close(it->first);
    throw std::runtime_error(message);
}

void startListenSocket(std::vector<Server> &servers, ListenFdMap &listenFdToServers)
{
    int fdepoll, fd, opt;
    std::map<std::string, int> UrlToFd;

    fdepoll = epoll_create(1);
    if(fdepoll == -1)
        throw std::runtime_error("Failed to build main organizer");
    for (size_t i = 0; i < servers.size(); i++)
    {
        std::string Url = servers[i].gethost() + ":" + intToString(servers[i].getport());
        std::map<std::string, int>::iterator found = UrlToFd.find(Url);
        if (found != UrlToFd.end())
        {
            listenFdToServers[found->second].push_back(&servers[i]);
            log("Additional virtual host ready on " + Url);
            continue;
        }
        fd = socket(AF_INET, SOCK_STREAM, 0);
        if (fd == -1)
            closeListenSockets(listenFdToServers, "Failed to build entrance socket", fd, fdepoll);
        if (!nonblocking(fd))
            closeListenSockets(listenFdToServers, "Failed to set non-blocking on listen socket", fd, fdepoll);
        opt = 1;
        if (setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0)
            closeListenSockets(listenFdToServers, "Failed to configure option socket", fd, fdepoll);
        struct sockaddr_in address;
        address.sin_family = AF_INET;
        address.sin_addr.s_addr = inet_addr((servers[i].gethost()).c_str());
        address.sin_port = htons(servers[i].getport());
        if (bind(fd, (struct sockaddr *)&address, sizeof(address)) < 0 || address.sin_addr.s_addr == INADDR_NONE)
            closeListenSockets(listenFdToServers, "Failed to bind entrance to " + Url, fd, fdepoll);
        if (listen(fd, 10) < 0)
            closeListenSockets(listenFdToServers, "Failed to listen at entrance ", fd, fdepoll);
        struct epoll_event ev;
        ev.events = EPOLLIN;
        ev.data.fd = fd;
        if(epoll_ctl(fdepoll, EPOLL_CTL_ADD, fd, &ev) < 0)
            closeListenSockets(listenFdToServers, "Failed added fd to epoll" + Url, fd, fdepoll);
        UrlToFd[Url] = fd;
        listenFdToServers[fd].push_back(&servers[i]);
        log("Ready for users on " + Url);
    }
    startConnection(listenFdToServers, fdepoll);
}