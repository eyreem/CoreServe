#include "Server.hpp"

void handleCGITimeout(std::map<int, ClientInfo>::iterator& it, int fdepoll, std::map<int, int>& cgiToClient, std::map<int, ClientInfo>& map)
{
    logWarning("⏳ CGI Timeout, killing CGI ");

    int readFd = it->second.cgi.getReadFd();

    if (readFd != -1)
    {
        epoll_ctl(fdepoll, EPOLL_CTL_DEL, readFd, NULL);
        cgiToClient.erase(readFd);
    }

    it->second.is_cgi_running = false;

    it->second.req.setStatusCode(504);
    it->second.req.setError();

    HttpResponse response(it->second.req, *it->second.selected, it->first, fdepoll, cgiToClient, map);
    it->second.headers = response.buildResponse();
    it->second.resp_read = 0;

    struct epoll_event ev_client;
    ev_client.events = EPOLLOUT;
    ev_client.data.fd = it->first;

    epoll_ctl(fdepoll, EPOLL_CTL_MOD, it->first, &ev_client);

    ++it;
}

void processCgiEvent(int event_fd, uint32_t event_flags, std::map<int, int>& cgiToClient, std::map<int, ClientInfo>& map, int fdepoll)
{
    int client_fd = cgiToClient[event_fd];

    if (map.find(client_fd) == map.end() || !map[client_fd].is_cgi_running || 
       (map[client_fd].cgi.getReadFd() != event_fd && map[client_fd].cgi.getWriteFd() != event_fd)) {
        close(event_fd);
        cgiToClient.erase(event_fd);
        return; 
    }

    if (event_flags & EPOLLOUT) {
        if (map[client_fd].cgi.writeBodyChunk() == -1) {
            epoll_ctl(fdepoll, EPOLL_CTL_DEL, event_fd, NULL);
            cgiToClient.erase(event_fd);
        }
    }
    
    if (event_flags & (EPOLLIN | EPOLLHUP | EPOLLERR)) {
        map[client_fd].cgi.readOutputChunk();
        
        if (map[client_fd].cgi.getReadFd() == -1) {
            map[client_fd].cgi.parseOutput();
            map[client_fd].is_cgi_running = false;
            map[client_fd].cgi.isDone();
            
            HttpResponse response(map[client_fd].req, *map[client_fd].selected, client_fd, fdepoll, cgiToClient, map);
            
            std::string sessionID = g_sessionManager.startSession(map[client_fd].req);
            response.setHeader("Set-Cookie", g_sessionManager.buildSetCookieHeader(sessionID));
            
            map[client_fd].headers = response.generateCgiResponse(map[client_fd].cgi);
            map[client_fd].resp_read = 0;
            
            epoll_ctl(fdepoll, EPOLL_CTL_DEL, event_fd, NULL);
            cgiToClient.erase(event_fd);
            
            struct epoll_event ev_client;
            ev_client.events = EPOLLOUT;
            ev_client.data.fd = client_fd;
            epoll_ctl(fdepoll, EPOLL_CTL_MOD, client_fd, &ev_client);
        }
    }
}