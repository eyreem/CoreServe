
#include "HttpResponse.hpp"
#include <sstream>

void HttpResponse::_matchLocation() {
    std::string uri = _request.getUri();
    std::vector<Location>& locations = _server.getlocation();
    size_t maxLength = 0;

    for (size_t i = 0; i < locations.size(); ++i) {
        std::string locPath = locations[i].getpath();
        
        if (uri.compare(0, locPath.length(), locPath) == 0) 
        {
            if (uri.length() == locPath.length() || uri[locPath.length()] == '/' || locPath == "/") {
                if (locPath.length() >= maxLength) {
                    maxLength = locPath.length();
                    _location = &locations[i];
                }
            }
        }
    }
}

std::string HttpResponse::_buildFullPath() 
{
    std::string root;
    std::string locPath;

    if (_location != NULL && !_location->getroot().empty()) 
        root = _location->getroot();
    else 
        root = _server.getroot();

    std::string reqPath = _request.getPath();
    
    if (_location != NULL) 
    {
        locPath = _location->getpath();
        if (!locPath.empty() && locPath != "/" && reqPath.compare(0, locPath.length(), locPath) == 0) 
        {
            reqPath = reqPath.substr(locPath.length());
            if (reqPath.empty()) 
                reqPath = "/";
        }
    }

    return root + reqPath;
}

bool HttpResponse::_isMethodAllowed(const std::string& method) {

    if (!_location) 
        return true;

    std::vector<std::string>& allowed = _location->getallowmethods();
    if (allowed.empty()) 
        return true;
    for (size_t i = 0; i < allowed.size(); ++i) 
    {
        if (allowed[i] == method) 
            return true; 
    }
    return false;
}

bool HttpResponse::_isCgiFile(const std::string& path) 
{
    size_t pos = path.find_last_of(".");
    if (pos == std::string::npos) return false;
    
    std::string ext = path.substr(pos);
    return (ext == ".py" || ext == ".php");
}

void HttpResponse::readfile(std::string& path)
{
    if (access(path.c_str(), F_OK) == -1) 
    {
        _statusCode = 404;
        return;
    }
    if (access(path.c_str(), R_OK) == -1) 
    {
        _statusCode = 403;
        return;
    } 
    {
        struct stat fileStat;
        if (stat(path.c_str(), &fileStat) == 0) 
        {
            std::stringstream ss;
            ss << fileStat.st_size;
            this->_contentLength = ss.str();
            
            this->responseFilePath = path; 
            this->_body = ""; 
        }
        else 
        {
            this->_statusCode = 500;
        }
    }
}

void HttpResponse::_loadErrorPage() 
{
    setreasonPhrase();

    std::string errorPageStr = (_server.geterrorpage()).find(_statusCode) != (_server.geterrorpage()).end() ? 
                                (_server.geterrorpage()).at(_statusCode) : "";
    std::string errorPath = "";

    if (!errorPageStr.empty()) {
        
        if (errorPageStr[0] != '/')
            errorPath = _server.getroot() + "/" + errorPageStr;
        else
            errorPath = _server.getroot() + errorPageStr;
    }

    if (!errorPath.empty() && access(errorPath.c_str(), R_OK) == 0) 
    {
        struct stat fileStat;
        if (stat(errorPath.c_str(), &fileStat) == 0 && fileStat.st_size > 0)
        {
            readfile(errorPath); 
            return;
        }
    }
    
    std::stringstream ss;
    std::string statusCode;
    std::stringstream codeStream;
    codeStream << _statusCode;
    statusCode = codeStream.str();
    
    std::string reasonPhrase = "Unknown Error";
    if (_statusMap.find(_statusCode) != _statusMap.end()) {
        reasonPhrase = _statusMap[_statusCode];
    }
    
    ss << "<!DOCTYPE html>\n"
       << "<html lang=\"en\">\n"
       << "<head>\n"
       << "    <meta charset=\"UTF-8\">\n"
       << "    <title>" << statusCode << " " << reasonPhrase << "</title>\n"
       << "    <style>\n"
       << "        body { font-family: sans-serif; background: linear-gradient(135deg, #667eea 0%, #764ba2 100%); min-height: 100vh; display: flex; align-items: center; justify-content: center; }\n"
       << "        .container { background: white; border-radius: 10px; padding: 60px 40px; text-align: center; }\n"
       << "        .status-code { font-size: 120px; font-weight: 700; color: #667eea; }\n"
       << "        .status-text { font-size: 32px; color: #333; }\n"
       << "    </style>\n"
       << "</head>\n"
       << "<body>\n"
       << "    <div class=\"container\">\n"
       << "        <div class=\"status-code\">" << statusCode << "</div>\n"
       << "        <div class=\"status-text\">" << reasonPhrase << "</div>\n"
       << "        <p>An error occurred while processing your request.</p>\n"
       << "    </div>\n"
       << "</body>\n"
       << "</html>";
    
    _body = ss.str();
    _contentType = "text/html";
    setContentLength(_body.length());
}
