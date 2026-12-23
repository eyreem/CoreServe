#ifndef HTTPREQUEST_HPP
#define HTTPREQUEST_HPP

#include <iostream>
#include <string>
#include <map>
#include <sstream>
#include <cstdlib>
#include <algorithm> 
#include <ctime>
#include <fcntl.h>
#include <fstream>   
#include <cstdio>    

class Server;

class HttpRequest {
    private :
        Server* _serverConfig;
        std::string _internalbuffer;
        std::string _method, _uri, _httpversion, _body;
        std::string _path, _queryString;
        std::map<std::string, std::string> _headers;
        size_t      _contentLength;
        size_t      _bodyBytesWritten;   
        int         _statusCode;
        bool        _chunked;

        std::string   _bodyFilePath;     
        std::ofstream _bodyFile;         

        bool        _isMultipart;
        std::string _multipartBoundary;  
        std::string _uploadFilename;     
        size_t      _bodyDataLength;     
        size_t      _epilogueLength;     

        enum State {
            REQUEST_LINE, HEADERS, WAITING_FOR_CONFIG, MULTIPART_HEADER,
            BODY, CHUNKED_BODY, DONE, ERROR
        } _state;

        static const size_t MAX_HEADER_SIZE = 8192;

        void _parse();
        void _handleRequestLine(const std::string& line);
        void _handleHeader(const std::string& line);
        void _prepareBodySetup();
        void _parseChunkedBody();
        void _parseMultipartHeader();
        bool _openBodyFile();           
        void _abortBodyFile();         
        std::string _getUploadDir() const;
        std::string _decodePercent(std::string uri);
        size_t _getMaxBodySize() const;

    public :
        HttpRequest()
            : _serverConfig(NULL), _contentLength(0), _bodyBytesWritten(0),
              _statusCode(200), _chunked(false), _isMultipart(false),
              _bodyDataLength(0), _epilogueLength(0), _state(REQUEST_LINE) {}

        HttpRequest(const HttpRequest& other);
        HttpRequest& operator=(const HttpRequest& other);

        ~HttpRequest() { _abortBodyFile(); }

        bool feed(const std::string &data); 
        
        void setServerConfig(Server* server);

        const std::string& getMethod()         const { return _method; }
        const std::string& getUri()            const { return _uri; }
        const std::string& getPath()           const { return _path; }
        const std::string& getQueryString()    const { return _queryString; }
        int   getStatusCode()                  const { return _statusCode; }
        void  setStatusCode(int code)                { _statusCode = code; }
        const std::string& getHttpVersion()    const { return _httpversion; }
        const std::map<std::string, std::string>& getHeaders() const { return _headers; }
        const std::string& getBody()           const { return _body; }
        const std::string& getBodyFilePath()   const { return _bodyFilePath; }
        const std::string& getUploadFilename() const { return _uploadFilename; }
        bool  isFinished()                     const { return _state == DONE; }
        bool  hasError()                       const { return _state == ERROR; }
        void  setError()                             { _state = ERROR; }
        size_t getContentLength()              const { return _contentLength; }
        void setHeader(const std::string& key, const std::string& value);
        bool headercomplete()                    const{return _state == WAITING_FOR_CONFIG || _state == BODY ||  _state == CHUNKED_BODY
                                                        || _state == DONE || _state == ERROR
                                                        || _state == MULTIPART_HEADER; }
};

std::string toLower(std::string s);

#endif