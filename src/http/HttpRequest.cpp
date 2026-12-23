#include "HttpRequest.hpp"
#include "../config/Server.hpp"
#include "../config/Location.hpp"
#include <sstream>
#include <sys/stat.h>


HttpRequest::HttpRequest(const HttpRequest& other)
    : _serverConfig(other._serverConfig),
      _internalbuffer(other._internalbuffer),
      _method(other._method),
      _uri(other._uri),
      _httpversion(other._httpversion),
      _body(other._body),
      _path(other._path),
      _queryString(other._queryString),
      _headers(other._headers),
      _contentLength(other._contentLength),
      _bodyBytesWritten(other._bodyBytesWritten),
      _statusCode(other._statusCode),
      _chunked(other._chunked),
      _bodyFilePath(other._bodyFilePath),
      _isMultipart(other._isMultipart),
      _multipartBoundary(other._multipartBoundary),
      _uploadFilename(other._uploadFilename),
      _bodyDataLength(other._bodyDataLength),
      _epilogueLength(other._epilogueLength),
      _state(other._state)
{}

HttpRequest& HttpRequest::operator=(const HttpRequest& other)
{
    if (this != &other)
    {
        if (_bodyFile.is_open())
            _bodyFile.close();

        _serverConfig      = other._serverConfig;
        _internalbuffer    = other._internalbuffer;
        _method            = other._method;
        _uri               = other._uri;
        _httpversion       = other._httpversion;
        _body              = other._body;
        _path              = other._path;
        _queryString       = other._queryString;
        _headers           = other._headers;
        _contentLength     = other._contentLength;
        _bodyBytesWritten  = other._bodyBytesWritten;
        _statusCode        = other._statusCode;
        _chunked           = other._chunked;
        _bodyFilePath      = other._bodyFilePath;
        _isMultipart       = other._isMultipart;
        _multipartBoundary = other._multipartBoundary;
        _uploadFilename    = other._uploadFilename;
        _bodyDataLength    = other._bodyDataLength;
        _epilogueLength    = other._epilogueLength;
        _state             = other._state;
    }
    return *this;
}



std::string toLower(std::string s) 
{
    for (size_t i = 0; i < s.length(); i++)
        s[i] = std::tolower(s[i]);
    return s;
}

std::string trim(const std::string& s) 
{
    std::string::size_type start = s.find_first_not_of(" \t\r\n");
    if (start == std::string::npos) 
        return "";
    std::string::size_type end = s.find_last_not_of(" \t\r\n");
    return s.substr(start, end - start + 1);
}


std::string HttpRequest::_decodePercent(std::string uri)
{
    std::string result;
    for (size_t i = 0; i < uri.length(); i++) 
    {
        if (uri[i] == '%' && i + 2 < uri.length()) 
        {
            std::string hex = uri.substr(i + 1, 2);
            char decodedChar = static_cast<char>(std::strtol(hex.c_str(), NULL, 16));
            result += decodedChar;
            i += 2;
        } 
        else 
        {
            result += uri[i];
        }
    }
    return result;
}

std::string HttpRequest::_getUploadDir() const
{
    if (!_serverConfig)
        return "/tmp";
    return _serverConfig->getroot() + "/uploads";
}


bool HttpRequest::_openBodyFile()
{
    std::string dir = _getUploadDir();

    mkdir(dir.c_str(), 0755);

    std::ostringstream ss;
    ss << dir << "/.tmp_body_" << reinterpret_cast<unsigned long>(this) << ".bin";
    _bodyFilePath = ss.str();

    _bodyFile.open(_bodyFilePath.c_str(), std::ios::out | std::ios::binary | std::ios::trunc);
    if (!_bodyFile.is_open())
    {
        _statusCode = 500;
        _state      = ERROR;
        return false;
    }
    return true;
}


void HttpRequest::_abortBodyFile()
{
    if (_bodyFile.is_open())
    {
        _bodyFile.close();
        if (!_bodyFilePath.empty())
        {
            std::remove(_bodyFilePath.c_str());
            _bodyFilePath.clear();
        }
    }
}


void HttpRequest::_handleHeader(const std::string& line) 
{
    size_t pos = line.find(":");
    if (pos == std::string::npos) 
    {
        _state = ERROR; _statusCode = 400;
        return;
    }
    std::string key   = toLower(trim(line.substr(0, pos)));
    std::string value = trim(line.substr(pos + 1));
    _headers[key] = value;
}

void HttpRequest::_handleRequestLine(const std::string& line) 
{
    std::stringstream ss(line);
    std::string m, u, v, extra;

    if (!(ss >> m >> u >> v) || (ss >> extra)) 
    {
        _statusCode = 400; 
        _state = ERROR; 
        return;
    }

    if (m != "GET" && m != "POST" && m != "DELETE") 
    {
        _statusCode = 501; 
        _state = ERROR; 
        return;
    }

    if (u.compare(0, 7, "http://") == 0) 
    {
        size_t pos = u.find('/', 7);
        u = (pos != std::string::npos) ? u.substr(pos) : "/";
    }

    if (u.empty() || u[0] != '/') 
    {
        _statusCode = 400; 
        _state = ERROR; 
        return;
    }
    
    if (v != "HTTP/1.0" && v != "HTTP/1.1") 
    {
        _statusCode = 400; 
        _state = ERROR; 
        return;
    }

    u = _decodePercent(u);

    if (u.find("/../") != std::string::npos || (u.length() >= 3 && u.compare(u.length() - 3, 3, "/..") == 0)) 
    {
        _statusCode = 400; 
        _state = ERROR;
        return;
    }
    
    _method = m; 
    _uri    = u; 
    _httpversion = v;

    size_t qpos = _uri.find('?');
    if (qpos != std::string::npos) {
        _path        = _uri.substr(0, qpos);
        _queryString = _uri.substr(qpos + 1);
    } else {
        _path        = _uri;
        _queryString = "";
    }

    _state = HEADERS;
}


void HttpRequest::_parse() 
{
    while (_state != DONE && _state != ERROR && _state != WAITING_FOR_CONFIG) 
    {
        if (_state == REQUEST_LINE || _state == HEADERS) 
        {
            size_t pos = _internalbuffer.find("\r\n");
            if (pos == std::string::npos) 
            {
                if (_internalbuffer.size() > MAX_HEADER_SIZE) 
                {
                    _state = ERROR; 
                    _statusCode = 400;
                }
                break;
            }
            std::string line = _internalbuffer.substr(0, pos);
            _internalbuffer.erase(0, pos + 2);

            if (_state == REQUEST_LINE) 
            {
                _handleRequestLine(line);
            } 
            else if (_state == HEADERS) 
            {
                if (line.empty()) 
                {
                    if (_httpversion == "HTTP/1.1" && _headers.find("host") == _headers.end())
                    {
                        _state = ERROR; 
                        _statusCode = 400;
                    } 
                    else
                    {
                        _state = WAITING_FOR_CONFIG;
                        return;
                    }
                } 
                else
                {
                    _handleHeader(line);
                }
            }
        }
        else if (_state == MULTIPART_HEADER)
        {
            _parseMultipartHeader();
            break;
        }
        else if (_state == BODY) 
        {
            if (_internalbuffer.empty())
                break;

            size_t targetBytes = _isMultipart ? _bodyDataLength : _contentLength;
            size_t need       = targetBytes - _bodyBytesWritten;
            size_t available  = _internalbuffer.size();
            size_t toWrite    = (available < need) ? available : need;

            _bodyFile.write(_internalbuffer.c_str(), static_cast<std::streamsize>(toWrite));
            _internalbuffer.erase(0, toWrite);
            _internalbuffer.clear();   
            _bodyBytesWritten += toWrite;

            if (_bodyBytesWritten >= targetBytes)
            {
                _bodyFile.flush();
                _bodyFile.close();
                _internalbuffer.clear();
                _state = DONE;
            }
            break;   
        }
        else if (_state == CHUNKED_BODY)
        {
            _parseChunkedBody();
            break;
        }
    }
}


void HttpRequest::_parseMultipartHeader()
{

    size_t hdrEnd = _internalbuffer.find("\r\n\r\n");
    if (hdrEnd == std::string::npos)
    {
        if (_internalbuffer.size() > MAX_HEADER_SIZE)
        {
            _statusCode = 400;
            _state      = ERROR;
        }
        return;
    }

    std::string partHeaders = _internalbuffer.substr(0, hdrEnd);
    size_t fnPos = partHeaders.find("filename=\"");
    if (fnPos != std::string::npos)
    {
        size_t fnEnd = partHeaders.find("\"", fnPos + 10);
        if (fnEnd != std::string::npos)
        _uploadFilename = partHeaders.substr(fnPos + 10, fnEnd - fnPos - 10);
    }
    
    size_t preambleLen = hdrEnd + 4;

    
    _epilogueLength = 4 + _multipartBoundary.length() + 4;  

    if (_contentLength <= preambleLen + _epilogueLength)
    {
        _isMultipart = false;
        _internalbuffer.clear();
        if (!_openBodyFile())
            return;
        _state = BODY;
        return;
    }

    _bodyDataLength = _contentLength - preambleLen - _epilogueLength;

    if (_getMaxBodySize() > 0 && _bodyDataLength > _getMaxBodySize())
    {
        _statusCode = 413;
        _state      = ERROR;
        return;
    }

    _internalbuffer.erase(0, preambleLen);
    
    if (!_openBodyFile())
    return;

    size_t available = _internalbuffer.size();
    size_t toWrite   = (available < _bodyDataLength) ? available : _bodyDataLength;

    if (toWrite > 0)
    {
        _bodyFile.write(_internalbuffer.c_str(), static_cast<std::streamsize>(toWrite));
        _bodyBytesWritten += toWrite;
    }
    _internalbuffer.clear();
    
    if (_bodyBytesWritten >= _bodyDataLength)
    {
        _bodyFile.flush();
        _bodyFile.close();
        _state = DONE;
    }
    else
    {
        _state = BODY;
    }
}


void HttpRequest::_prepareBodySetup()
{
    if (_headers.count("transfer-encoding") 
        && toLower(_headers["transfer-encoding"]) == "chunked")
    {
        _chunked = true;
        if (!_openBodyFile())
            return;
        _state = CHUNKED_BODY;
    }
    else if (_headers.count("content-length")) 
    {
        _contentLength = std::strtoul(_headers["content-length"].c_str(), NULL, 10);
        if (_getMaxBodySize() > 0 && _contentLength > _getMaxBodySize())
        {
            _statusCode = 413;
            _state      = ERROR;
            return;
        }
        if (_contentLength == 0)
        {
            _state = DONE;
            return;
        }

        if (_headers.count("content-type"))
        {
            std::string ct = _headers["content-type"];
            if (ct.find("multipart/form-data") != std::string::npos)
            {
                size_t bPos = ct.find("boundary=");
                if (bPos != std::string::npos)
                {
                    _isMultipart = true;
                    _multipartBoundary = ct.substr(bPos + 9);
                    if (!_multipartBoundary.empty() && _multipartBoundary[0] == '"')
                    {
                        _multipartBoundary.erase(0, 1);
                        size_t q = _multipartBoundary.find('"');
                        if (q != std::string::npos)
                            _multipartBoundary.erase(q);
                    }
                    _state = MULTIPART_HEADER;
                    return;
                }
            }
        }

        if (!_openBodyFile())
            return;
        _state = BODY;
    } 
    else if (_method == "POST") 
    {
        _state = ERROR; 
        _statusCode = 400;
    } 
    else 
    {
        _state = DONE;
    }
}
void HttpRequest::_parseChunkedBody()
{
    while (_state == CHUNKED_BODY)
    {
        size_t pos = _internalbuffer.find("\r\n");
        if (pos == std::string::npos)
            return;

        std::string sizeLine = _internalbuffer.substr(0, pos);
        char *endptr = NULL;
        unsigned long chunkSize = std::strtoul(sizeLine.c_str(), &endptr, 16);

        if (endptr == sizeLine.c_str())
        {
            _statusCode = 400;
            _state      = ERROR;
            _abortBodyFile();
            return;
        }

        if (chunkSize == 0)
        {
            if (_internalbuffer.size() < pos + 4)
                return; 
            _internalbuffer.erase(0, pos + 4);
            _contentLength = _bodyBytesWritten;
            _bodyFile.flush();
            _bodyFile.close();
            _state = DONE;
            return;
        }

        if (_internalbuffer.size() < pos + 2 + chunkSize + 2)
            return; 

        if (_getMaxBodySize() > 0 && _bodyBytesWritten + chunkSize > _getMaxBodySize())
        {
            _statusCode = 413;
            _state      = ERROR;
            _abortBodyFile();
            return;
        }

        _bodyFile.write(_internalbuffer.c_str() + pos + 2, static_cast<std::streamsize>(chunkSize));
        _bodyBytesWritten += chunkSize;

        _internalbuffer.erase(0, pos + 2 + chunkSize + 2);
    }
}


bool HttpRequest::feed(const std::string &data) 
{
    _internalbuffer += data;
    
    if (_state == REQUEST_LINE && !_internalbuffer.empty()) 
    {
        if (_internalbuffer[0] < 'A' || _internalbuffer[0] > 'Z') 
        {
            _statusCode = 400;
            _state      = ERROR;
            return true;
        }
    }
    _parse();
    return (_state == DONE || _state == ERROR);
}

void HttpRequest::setHeader(const std::string& key, const std::string& value) {
    std::string lowerKey = key;
    for (size_t i = 0; i < lowerKey.length(); ++i) {
        lowerKey[i] = std::tolower(static_cast<unsigned char>(lowerKey[i]));
    }
    _headers[lowerKey] = value;
}

size_t HttpRequest::_getMaxBodySize() const
{
    if (!_serverConfig) 
        return 1048576; 

    return _serverConfig->getmaxBody();
}

void HttpRequest::setServerConfig(Server* server) 
{ 
    _serverConfig = server; 
    if (_state == WAITING_FOR_CONFIG) {
        _prepareBodySetup();
        if (_state != ERROR && _state != WAITING_FOR_CONFIG)
            _parse();
    }
}

