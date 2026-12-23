#include "../webserver.hpp"


#define COLOR_RED "\033[1;31m"
#define COLOR_GREEN "\033[1;32m"
#define COLOR_YELLOW "\033[1;33m"
#define COLOR_BLUE "\033[1;34m"
#define COLOR_ORANGE "\033[38;5;208m"
#define COLOR_BOLD "\033[1m"
#define COLOR_RESET "\033[0m"

void log(const std::string &message)
{
    time_t now = time(0);
    struct tm *timeinfo = localtime(&now);
    char buffer[30];
    strftime(buffer, sizeof(buffer), "%d-%m-%Y %H:%M:%S", timeinfo);
    std::cout << COLOR_BOLD << "[" << buffer << "] " << COLOR_BLUE << "[INFO]" << COLOR_RESET << COLOR_BOLD << " " << message << COLOR_RESET << std::endl;
}

void logSuccess(const std::string &message)
{
    time_t now = time(0);
    struct tm *timeinfo = localtime(&now);
    char buffer[30];
    strftime(buffer, sizeof(buffer), "%d-%m-%Y %H:%M:%S", timeinfo);
    std::cout << COLOR_BOLD << "[" << buffer << "] " << COLOR_GREEN << "[SUCCESS]" << COLOR_RESET << COLOR_BOLD << " " << message << COLOR_RESET << std::endl;
}

void logError(const std::string &message)
{
    time_t now = time(0);
    struct tm *timeinfo = localtime(&now);
    char buffer[30];
    strftime(buffer, sizeof(buffer), "%d-%m-%Y %H:%M:%S", timeinfo);
    std::cerr << COLOR_BOLD << "[" << buffer << "] " << COLOR_RED << "[ERROR]" << COLOR_RESET << COLOR_BOLD << " " << message << COLOR_RESET << std::endl;
}

void logWarning(const std::string &message)
{
    time_t now = time(0);
    struct tm *timeinfo = localtime(&now);
    char buffer[30];
    strftime(buffer, sizeof(buffer), "%d-%m-%Y %H:%M:%S", timeinfo);
    std::cout << COLOR_BOLD << "[" << buffer << "] " << COLOR_YELLOW << "[WARNING]" << COLOR_RESET << COLOR_BOLD << " " << message << COLOR_RESET << std::endl;
}

void logClose(const std::string &message)
{
    time_t now = time(0);
    struct tm *timeinfo = localtime(&now);
    char buffer[30];
    strftime(buffer, sizeof(buffer), "%d-%m-%Y %H:%M:%S", timeinfo);
    std::cout << COLOR_BOLD << "[" << buffer << "] " << COLOR_ORANGE << "[CLOSED]" << COLOR_RESET << COLOR_BOLD << " " << message << COLOR_RESET << std::endl;
}