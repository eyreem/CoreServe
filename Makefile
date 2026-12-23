NAME        = webserv
CXX         = c++
CXXFLAGS    = -Wall -Wextra -Werror -std=c++98 -fsanitize=address -I./src -I./src/cgi -I./src/http -I./src/server -I./src/config
RM          = rm -rf

SRCS        = \
              src/main.cpp \
              src/config/ConfigFileParsing.cpp \
              src/config/Location.cpp \
              src/config/Server.cpp \
              src/server/clientRead.cpp \
              src/server/clientWrite.cpp \
              src/server/logs.cpp \
              src/server/startConnection.cpp \
              src/server/utils.cpp \
              src/server/cgi.cpp \
              src/http/HttpRequest.cpp \
              src/http/HttpResponse.cpp \
              src/http/HttpResponseMime.cpp \
              src/http/HttpResponseParser.cpp \
              src/http/HttpResponseUtils.cpp \
              src/cgi/CGI.cpp \
              src/cgi/Session.cpp

OBJS = $(SRCS:.cpp=.o)

all: $(NAME)

$(NAME): $(OBJS)
	@$(CXX) $(CXXFLAGS)  -o $(NAME) $(OBJS)
	@echo "✅ $(NAME) compiled successfully!"

clean:
	@$(RM) $(OBJS)
	@echo "🧹 Objects cleaned!"

fclean: clean
	@$(RM) $(NAME)
	@echo "🧹 $(NAME) binary cleaned!"

re: fclean all

.SECONDARY: $(OBJS)

.PHONY: all clean fclean re