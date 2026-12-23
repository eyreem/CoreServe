
#include "HttpResponse.hpp"

void HttpResponse::setContentType(const std::string& path) 
{
    size_t pos = path.find_last_of(".");
    if (pos == std::string::npos)
    {
        _contentType = "application/octet-stream";  
        return;
    }
    std::string ext = path.substr(pos + 1);

    std::map<std::string, std::string> Types;
    Types["html"] = "text/html";
    Types["htm"]  = "text/html";
    Types["css"]  = "text/css";
    Types["js"]   = "application/javascript";
    Types["jpg"]  = "image/jpeg";
    Types["jpeg"] = "image/jpeg";
    Types["png"]  = "image/png";
    Types["gif"]  = "image/gif";
    Types["svg"]  = "image/svg+xml";
    Types["ico"]  = "image/x-icon";
    Types["json"] = "application/json";
    Types["xml"]  = "application/xml";
    Types["pdf"]  = "application/pdf";
    Types["mp4"]  = "video/mp4";
    Types["txt"]  = "text/plain";

    if (Types.count(ext))
        _contentType = Types[ext];
    else 
        _contentType = "application/octet-stream"; 
}

void HttpResponse::setreasonPhrase() 
{
    if (_statusMap.find(_statusCode) != _statusMap.end()) 
        _reasonPhrase = _statusMap[_statusCode];
    else
        _reasonPhrase = "Unknown Status";
}

void HttpResponse::fill_statusmap()
{
    _statusMap[200] = "OK";
    _statusMap[201] = "Created";
    _statusMap[202] = "Accepted";
    _statusMap[204] = "No Content";
    _statusMap[301] = "Moved Permanently";
    _statusMap[302] = "Moved Temporarily";
    _statusMap[304] = "Not Modified";
    _statusMap[400] = "Bad Request";
    _statusMap[401] = "Unauthorized";
    _statusMap[403] = "Forbidden";
    _statusMap[404] = "Not Found";
    _statusMap[405] = "Method Not Allowed";
    _statusMap[413] = "Payload Too Large";
    _statusMap[500] = "Internal Server Error";
    _statusMap[501] = "Not Implemented";
    _statusMap[502] = "Bad Gateway";
    _statusMap[503] = "Service Unavailable";
}
