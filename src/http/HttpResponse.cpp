#include "../cgi/CGI.hpp"
#include "../cgi/Session.hpp"
#include <sstream>
#include "HttpResponse.hpp"
#include <cstdio>
#include <cctype>
#include <cerrno>

bool parseStatusHeader(const std::string& statusLine, int& code)
{
    std::istringstream iss(statusLine);
    int parsed = 0;
    if (!(iss >> parsed))
        return false;
    if (parsed < 100 || parsed > 599)
        return false;
    code = parsed;
    return true;
}

HttpResponse::HttpResponse(HttpRequest req, Server& srv, int client_fd, int fdepoll, std::map<int, int>& cgiToClient, std::map<int, ClientInfo>& map) 
    : _request(req), _server(srv), _location(NULL), _statusCode(200),
      _client_fd(client_fd), _fdepoll(fdepoll), _cgiToClient(cgiToClient), _map(map)
{
    fill_statusmap();
    _matchLocation(); 
}

std::string HttpResponse::getResponseFilePath() const
{
    return responseFilePath;
}

void HttpResponse::sethttpversion(std::string httpversion) 
{
    _httpversion = httpversion;
}

void HttpResponse::setHeader(const std::string& key, const std::string& value){
    _headers[key] = value;
}

void HttpResponse::setContentLength(size_t value)
{
    std::stringstream ss;
    ss << value;
    _contentLength = ss.str();
}

void HttpResponse::_applyCgiHeaders(const std::map<std::string, std::string>& cgiHeaders)
{
    bool hasContentType = false;

    for (std::map<std::string, std::string>::const_iterator it = cgiHeaders.begin(); it != cgiHeaders.end(); ++it)
    {
        const std::string lowerKey = toLower(it->first);
        if (lowerKey == "status")
        {
            int parsedStatus = 0;
            if (!parseStatusHeader(it->second, parsedStatus))
            {
                _statusCode = 500;
                return;
            }
            _statusCode = parsedStatus;
        }
        else if (lowerKey == "content-type")
        {
            _contentType = it->second;
            hasContentType = true;
        }
        else if (lowerKey == "content-length")
        {
            continue;
        }
        else
        {
            _headers[it->first] = it->second;
        }
    }

    if (!hasContentType && _headers.find("Location") == _headers.end()) {
        _statusCode = 502;
    } else if (!hasContentType) {
        _contentType = "text/html";
    }

    setContentLength(_body.size());
}

bool HttpResponse::checkPermission(const std::string& path)
{
    if (access(path.c_str(), F_OK) != 0)
    {
        _statusCode = 404;
        return false;
    }

    struct stat fileInfo;

    if (stat(path.c_str(), &fileInfo) != 0)
    {
        _statusCode = 404;
        return false;
    }

    if (fileInfo.st_size == 0)
    {
        _statusCode = 502;
        return false;
    }

    if (access(path.c_str(), X_OK) != 0)
    {
        _statusCode = 403;
        return false;
    }

    return true;
}

void HttpResponse::handleGet() 
{
    std::string fullPath = _buildFullPath();
    struct stat fileInfo;

    if (stat(fullPath.c_str(), &fileInfo) != 0) {
        _statusCode = 404; 
        return;
    }

    if (_location != NULL && !_location->getcgipass().empty()) 
    {
            if(!checkPermission(fullPath))
                return;
            CGI& cgi = _map[_client_fd].cgi;
            cgi.reset();
            cgi.setHasRequestBody(false);
            cgi.setScriptPath(fullPath);
            std::string ext = fullPath.substr(fullPath.find_last_of("."));
            cgi.setInterpreter(_location->getcgipass()[ext]);
            cgi.buildEnvironment(_request, _server, *_location);
            cgi.setTimeout(2);
            
            if (cgi.startCGI()) {
                _map[_client_fd].is_cgi_running = true;

                int readFd = cgi.getReadFd();
                _cgiToClient[readFd] = _client_fd;
                
                struct epoll_event ev_in;
                ev_in.events = EPOLLIN;
                ev_in.data.fd = readFd;
                epoll_ctl(_fdepoll, EPOLL_CTL_ADD, readFd, &ev_in);
                
                cgi.writeBodyChunk();
                close(cgi.getWriteFd());
            } else {
                _statusCode = 500;
            }
            return;
    }

    if (S_ISDIR(fileInfo.st_mode)) 
    {
        std::vector<std::string> indices;
        
        if (_location != NULL) indices = _location->getindex();
        else indices = _server.getindex();

        bool indexFound = false;

        for (size_t i = 0; i < indices.size(); ++i) 
        {
            std::string indexPath = fullPath;
            if (fullPath[fullPath.length() - 1] != '/') 
                indexPath += "/";
            indexPath += indices[i];

            if (access(indexPath.c_str(), R_OK) == 0) 
            {
                readfile(indexPath);      
                setContentType(indexPath); 
                indexFound = true;
                break;                    
            }
        }
        
        if (!indexFound) 
        {
            if (_location && _location->getautoindex())
            {
                _body = _generateAutoindex(fullPath);
                if (_body.empty()) _statusCode = 403; 
                else 
                {
                    _statusCode = 200;
                    _contentType = "text/html";
                    setContentLength(_body.length());
                }
            }
            else _statusCode = 403;
        }
    } 
    else 
    {
        readfile(fullPath);
        setContentType(fullPath);
    }
}

void HttpResponse::handlePost()
{
    if (_server.getmaxBody() > 0 && _request.getContentLength() > _server.getmaxBody())
    {
        _statusCode = 413;
        return;
    }

    std::ifstream ofs (_request.getBodyFilePath().c_str(), std::ios::in | std::ios::binary);
    if (!ofs.is_open())    {
        _statusCode = 500;
        return;
    }
    std::ostringstream bodyStream;
    bodyStream << ofs.rdbuf();
    std::string body = bodyStream.str();
    ofs.close();

    if (_location != NULL && !_location->getcgipass().empty())
    {
        std::string fullPath = _buildFullPath();
        if (_isCgiFile(fullPath))
        {
            if(!checkPermission(fullPath))
                return;
            CGI& cgi = _map[_client_fd].cgi;
            cgi.reset();
            cgi.setHasRequestBody(true);
            cgi.setScriptPath(fullPath);
            std::string ext = fullPath.substr(fullPath.find_last_of("."));
            cgi.setInterpreter(_location->getcgipass()[ext]);
            cgi.setBody(body);
            cgi.buildEnvironment(_request, _server, *_location);
            cgi.setTimeout(2);
            
            if (cgi.startCGI()) {
                _map[_client_fd].is_cgi_running = true;

                int readFd = cgi.getReadFd();
                int writeFd = cgi.getWriteFd();

                _cgiToClient[readFd] = _client_fd;
                struct epoll_event ev_in;
                ev_in.events = EPOLLIN;
                ev_in.data.fd = readFd;
                epoll_ctl(_fdepoll, EPOLL_CTL_ADD, readFd, &ev_in);

                if (writeFd != -1) {
                    _cgiToClient[writeFd] = _client_fd;
                    struct epoll_event ev_out;
                    ev_out.events = EPOLLOUT;
                    ev_out.data.fd = writeFd;
                    epoll_ctl(_fdepoll, EPOLL_CTL_ADD, writeFd, &ev_out);
                }
            } else {
                _statusCode = 500;
            }
            return;
        }
    }

    std::string uploadDir;
    if (_location != NULL && !_location->getuploadstore().empty())
        uploadDir = _location->getuploadstore();
    else
        uploadDir = _server.getroot() + "/uploads";

    std::string fileName = _request.getUploadFilename();
    if (fileName.empty())
    {
        fileName = _request.getPath().substr(_request.getPath().find_last_of("/") + 1);
        if (fileName.empty() || fileName == " ")
            fileName = "uploaded_file.bin";
    }


    const std::string& tempPath = _request.getBodyFilePath();
    std::string destPath = uploadDir + "/" + fileName;

    if (tempPath.empty())
    {
        _statusCode = 500;
        return;
    }

    if (std::rename(tempPath.c_str(), destPath.c_str()) != 0)
    {
        _statusCode = 500;
        return;
    }

    _statusCode  = 201;
    _body        = "<html><body><h1>File Created Successfully!</h1></body></html>";
    _contentType = "text/html";
    setContentLength(_body.length());
}

void HttpResponse::handleDelete() 
{
    std::string fullPath = _buildFullPath();
    struct stat fileInfo;

    if (stat(fullPath.c_str(), &fileInfo) != 0) 
    { 
        _statusCode = 404; 
        return; 
    }

    if (S_ISDIR(fileInfo.st_mode)) 
    { 
        _statusCode = 403; 
        return; 
    } 

    if (access(fullPath.c_str(), W_OK) != 0)
    {
        _statusCode = 403;
        return;
    }

    if (std::remove(fullPath.c_str()) == 0) 
    {
        _statusCode = 204;
        _body = "";
        setContentLength(0);
    }
    else 
        _statusCode = 500;
}

std::string HttpResponse::generateFinalResponse()
{
    setreasonPhrase();

    _httpversion = "HTTP/1.0"; 
    
    std::string response = _httpversion + " " + intToString(_statusCode) + " " + _reasonPhrase + "\r\n";
    
    if (!_contentType.empty())
        response += "Content-Type: " + _contentType + "\r\n";
    if (!_contentLength.empty())
        response += "Content-Length: " + _contentLength + "\r\n";
    
    for (std::map<std::string, std::string>::iterator it = _headers.begin(); it != _headers.end(); ++it) {
        response += it->first + ": " + it->second + "\r\n";
    }

    response += "Connection: close\r\n";
    
    response += "\r\n"; 
    
    if (!_body.empty()) {
        response += _body;
    }
    return response;
}

std::string HttpResponse::buildResponse() 
{
    if (_request.hasError()) 
    {
        _statusCode = _request.getStatusCode();
        _loadErrorPage();
        return generateFinalResponse();
    }

    if (_location != NULL && _location->getredirection().first != 0) 
    {
        _statusCode = _location->getredirection().first; 
        _headers["Location"] = _location->getredirection().second;
        return generateFinalResponse();
    }

    if (!_isMethodAllowed(_request.getMethod())) {
        _statusCode = 405; 
    } 
    else {
        if (_request.getMethod() == "GET") 
            handleGet();
        else if (_request.getMethod() == "POST") 
            handlePost();
        else if (_request.getMethod() == "DELETE") 
            handleDelete();
        else
            _statusCode = 501; 
    }

    if (_statusCode >= 400 && _body.empty()) 
        _loadErrorPage();
    return generateFinalResponse();
}

std::string HttpResponse::generateCgiResponse(CGI& cgi) {
    _body = cgi.getOutput();
    _applyCgiHeaders(cgi.getHeaders());
    
    std::string rawOutput = cgi.getRawOutput();
    bool missingSperator = (rawOutput.find("\r\n\r\n") == std::string::npos && 
                             rawOutput.find("\n\n") == std::string::npos);
    if (cgi.getExitStatus() != 0 || (_body.empty() && cgi.getHeaders().empty()) || missingSperator) {
        _statusCode = 502; 
        _body.clear();
        _headers.clear();
        _loadErrorPage(); 
    }
    
    return generateFinalResponse();
}
